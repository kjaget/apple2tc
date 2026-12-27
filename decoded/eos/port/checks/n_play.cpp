// The program's network layer (P17 T8): two and three NetPlay objects over 127.0.0.1, driven as
// the screens drive them, from the lobby through 4 quarters, then leaving; then a game that is
// saved, resumed and rejoined (P17 T10).
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "../frontend/host/NetPlay.hpp"
#include "../net/SeatView.hpp"
#include "../net/socket/TcpLink.hpp"
#include "../relay/RelayCore.hpp"
#include "NetGame.hpp"
#include "RandomPlay.hpp"
#include "Require.hpp"

namespace {

using namespace eos::checks;
namespace fe = eos::frontend;
namespace app = eos::app;
namespace net = eos::net;
using fe::host::NetPlay;
using fe::host::NetPlayOptions;

constexpr unsigned kQuarters = 4;
constexpr unsigned kMoves = 10;
constexpr unsigned kAttempts = 1500;

struct Player {
  fe::UiState ui;
  std::unique_ptr<NetPlay> play;

  explicit Player(const NetPlayOptions &options) : play(std::make_unique<NetPlay>(options)) {}

  void apply(const app::Intent &intent) {
    app::Intents intents;
    intents.list.push_back(intent);
    play->apply(ui, intents);
  }
};

constexpr const char *kKey = "0123456789ABCDEFGHJKMNPQRSTUVWXY";

// A relay on 127.0.0.1, run by the table it is given to.
struct Relay {
  std::unique_ptr<net::TcpListener> listener;
  std::unique_ptr<eos::relay::RelayCore> core;
  std::uint16_t port{};

  void start() {
    const eos::relay::RelayLimits limits;
    net::ListenOptions options;
    options.address = "127.0.0.1";
    options.port = port; // 0 the first time, then the same again
    options.receiveLimit = limits.guestFrame;
    options.outbound = limits.guestOutbound;
    listener = std::make_unique<net::TcpListener>(options);
    EOS_REQUIRE(listener->ok());
    port = listener->port();
    core =
        std::make_unique<eos::relay::RelayCore>(*listener, std::vector<std::string>{kKey}, limits);
  }
  void stop() {
    core.reset();
    listener.reset();
  }
  std::string name() const {
    return "127.0.0.1:" + std::to_string(port);
  }
};

struct Table {
  std::vector<std::unique_ptr<Player>> players;
  std::uint64_t now{1000};
  Relay *relay{}; // ticked with the players, when there is one

  void step() {
    ++now;
    if (relay && relay->core) {
      relay->core->tick(now);
      (void)relay->core->takeEvents();
    }
    for (auto &player : players)
      player->play->poll(player->ui, now);
    std::this_thread::sleep_for(std::chrono::microseconds(200));
  }
  // Polls everybody until done() is true; fails after 15 s.
  void until(const std::function<bool()> &done) {
    const auto end = std::chrono::steady_clock::now() + std::chrono::seconds(15);
    while (!done()) {
      EOS_REQUIRE(std::chrono::steady_clock::now() < end);
      step();
    }
  }
  bool all(const std::function<bool(const Player &)> &holds) const {
    for (const auto &player : players) {
      if (!holds(*player))
        return false;
    }
    return true;
  }
};

NetPlayOptions options(const std::string &folder, std::uint16_t lanPort) {
  NetPlayOptions result;
  result.folder = folder;
  result.port = 0;
  result.lanPort = lanPort;
  result.loopbackSearch = true;
  return result;
}

// Every guest's copy is its view of the host's state at the start of the quarter.
void sameViews(const Table &table) {
  // save() now gives the network save of P17 3.10, whose `start` is the host's full state.
  const auto bytes = table.players[0]->play->save();
  EOS_REQUIRE(bytes);
  const auto save = net::readNetSave(*bytes);
  EOS_REQUIRE(save);
  eos::state::GameState full;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(full, save->start)));
  for (const auto &player : table.players) {
    EOS_REQUIRE(
        saved(player->play->game().state()) == saved(net::seatView(full, player->ui.net.seat)));
  }
}

void play(const std::string &folder, std::size_t people, unsigned seed) {
  std::filesystem::remove_all(folder);
  std::vector<std::string> folders;
  for (std::size_t p = 0; p < people; ++p) {
    folders.push_back(folder + "/" + std::to_string(p));
    std::filesystem::create_directories(folders.back());
  }
  const std::vector<std::string> names{"Ann", "Bob", "Cyd"};

  Table table;
  table.players.push_back(std::make_unique<Player>(options(folders[0], 0)));
  Player &host = *table.players[0];
  table.step();
  host.ui.net.name = names[0];
  auto setup = netSetup(seed, people, false);
  setup.players[0].name = names[0];
  host.ui.netRequests.push_back(fe::OpenLobby{setup, 0});
  table.step();
  EOS_REQUIRE(host.ui.screen == fe::Screen::Lobby && host.play->active() && host.play->hosting());
  table.until([&] { return host.ui.net.phase == fe::NetPhase::Lobby; });
  EOS_REQUIRE(host.ui.net.host && host.ui.net.code.size() == fe::kNetCodeLength);
  EOS_REQUIRE(!host.ui.net.reach.empty() && host.play->port() != 0 && host.play->lanPort() != 0);
  const std::string address = "127.0.0.1:" + std::to_string(host.play->port());

  // Somebody with a wrong code is told so and stays on the Network screen.
  {
    table.players.push_back(std::make_unique<Player>(options("", host.play->lanPort())));
    Player &stranger = *table.players.back();
    stranger.ui.screen = fe::Screen::Network;
    stranger.ui.net.name = "Eve";
    stranger.ui.netRequests.push_back(fe::Search{true});
    table.until([&] { return !stranger.ui.net.lanGames.empty(); });
    EOS_REQUIRE(stranger.ui.net.lanGames[0].name == names[0]);
    EOS_REQUIRE(stranger.ui.net.lanGames[0].openSeats == people - 1);
    std::string wrong = host.ui.net.code;
    wrong[0] = wrong[0] == 'A' ? 'B' : 'A';
    stranger.ui.netRequests.push_back(fe::Join{address, wrong});
    table.until([&] { return !stranger.ui.net.message.empty(); });
    EOS_REQUIRE(stranger.ui.net.message == "Wrong code.");
    EOS_REQUIRE(stranger.ui.screen == fe::Screen::Network && !stranger.play->active());
    table.players.pop_back();
  }

  for (std::size_t p = 1; p < people; ++p) {
    table.players.push_back(std::make_unique<Player>(options(folders[p], host.play->lanPort())));
    Player &guest = *table.players.back();
    guest.ui.screen = fe::Screen::Network;
    guest.ui.net.name = names[p];
    guest.ui.netRequests.push_back(fe::Join{address, host.ui.net.code});
    table.until([&] { return guest.ui.screen == fe::Screen::Lobby; });
    EOS_REQUIRE(!guest.ui.net.host && guest.ui.net.seat == p);
    EOS_REQUIRE(!guest.play->maySave(guest.ui) && !guest.play->save());
  }
  table.until([&] {
    return table.all([&](const Player &player) {
      return player.ui.net.seats[people - 1].presence == fe::NetPresence::Here;
    });
  });

  host.ui.netRequests.push_back(fe::StartGame{});
  table.until([&] {
    return table.all([](const Player &player) {
      return player.play->playing() && player.ui.screen == fe::Screen::Gameplay;
    });
  });
  for (const auto &player : table.players) {
    EOS_REQUIRE(player->ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(player->ui.net.phase == fe::NetPhase::Playing);
    EOS_REQUIRE(player->ui.player == player->ui.net.seat);
  }
  sameViews(table);
  EOS_REQUIRE(host.play->maySave(host.ui));

  std::mt19937 random(seed);
  std::size_t moves = 0;
  unsigned quarters = 0;
  for (; quarters < kQuarters && host.play->game().phase() == eos::game::Phase::kPlayerTurn;
       ++quarters) {
    const auto quarter = host.play->game().state().quarter;
    for (std::size_t p = people; p-- > 0;) {
      Player &player = *table.players[p];
      player.ui.modal = fe::Modal::None;
      unsigned accepted = 0;
      for (unsigned n = 0; n < kAttempts && accepted < kMoves; ++n) {
        const auto before = saved(player.play->game().state());
        player.apply(app::Intent{eos::game::Command{
            randomCommand(random, player.play->game().state(), player.ui.net.seat, false)}});
        if (saved(player.play->game().state()) != before)
          ++accepted;
        table.step();
      }
      moves += accepted;
      if (p == 0)
        break; // the host ends last, below
      player.apply(app::Intent{eos::game::Command{eos::game::NextQuarter{}}});
      EOS_REQUIRE(player.play->playing());
      table.step();
      // After the end a command is refused with what to do about it.
      player.apply(
          app::Intent{eos::game::Command{eos::game::RenameStation{player.ui.net.seat, 0, "Late"}}});
      EOS_REQUIRE(
          player.ui.status == "You have ended the quarter. Take it back to change something.");
      table.until([&] {
        return host.ui.net.seats[p].progress == fe::NetProgress::Ended && player.ui.net.ended;
      });
      // Taken back and ended again.
      if (quarters == 1) {
        player.ui.netRequests.push_back(fe::TakeBack{});
        table.until([&] {
          return host.ui.net.seats[p].progress == fe::NetProgress::Playing && !player.ui.net.ended;
        });
        player.apply(app::Intent{eos::game::Command{eos::game::NextQuarter{}}});
        table.until([&] { return host.ui.net.seats[p].progress == fe::NetProgress::Ended; });
      }
    }
    EOS_REQUIRE(host.play->game().state().quarter == quarter);
    host.apply(app::Intent{eos::game::Command{eos::game::NextQuarter{}}});
    table.until([&] {
      return table.all([&](const Player &player) {
        return player.play->game().state().quarter == quarter + 1 && !player.ui.net.ended;
      });
    });
    sameViews(table);
  }

  // Restart is the host's only.
  Player &guest = *table.players[1];
  guest.apply(app::Intent{app::RestartMission{}});
  EOS_REQUIRE(guest.ui.status == "Only the host can restart the mission.");
  guest.apply(app::Intent{app::PlayOn{}});
  EOS_REQUIRE(guest.ui.status == "Only the host can play on.");
  if (host.play->game().phase() == eos::game::Phase::kPlayerTurn) {
    host.apply(app::Intent{app::PlayOn{}});
    EOS_REQUIRE(host.ui.status == "The mission has not ended.");
  }
  guest.apply(app::Intent{app::BackToTitle{}});
  EOS_REQUIRE(guest.ui.modal == fe::Modal::ConfirmLeave && guest.play->active());
  host.apply(app::Intent{app::RestartMission{}});
  table.until([&] {
    return table.all([](const Player &player) {
      return player.play->game().state().quarter == 1 && player.ui.modal == fe::Modal::Briefing;
    });
  });
  sameViews(table);

  // A guest leaves: the host sees the seat away.
  fe::leaveNetworkGame(guest.ui);
  table.until([&] { return host.ui.net.seats[1].presence == fe::NetPresence::Away; });
  EOS_REQUIRE(!guest.play->active() && guest.ui.net.phase == fe::NetPhase::Off);
  EOS_REQUIRE(guest.ui.screen == fe::Screen::Title && guest.ui.net.name == names[1]);

  // The host closes the window: the others are told that the game is gone.
  fe::leaveNetworkGame(host.ui);
  host.play->shutdown(host.ui);
  EOS_REQUIRE(!host.play->active());
  for (std::size_t p = 2; p < people; ++p) {
    Player &other = *table.players[p];
    table.until([&] { return !other.play->active(); });
    EOS_REQUIRE(other.ui.screen == fe::Screen::Network && !other.ui.net.message.empty());
  }

  // What is kept for the next time.
  table.players.clear();
  Player again(options(folders[1], 0));
  again.play->poll(again.ui, 1);
  EOS_REQUIRE(again.ui.net.name == names[1] && again.ui.net.address == address);
  // Unknown keys and bad values are ignored.
  std::ofstream(folders[1] + "/network.cfg", std::ios::binary)
      << "colour=red\nname=Dee\r\ntimer=7\ntimer=15\nnonsense\n";
  Player edited(options(folders[1], 0));
  edited.play->poll(edited.ui, 1);
  EOS_REQUIRE(edited.ui.net.name == "Dee" && edited.ui.net.timerMinutes == 15);
  EOS_REQUIRE(edited.ui.net.address.empty());

  std::filesystem::remove_all(folder);
  std::cout << people << " people: " << quarters << " quarters, " << moves << " moves\n";
}

net::Bytes bytesOf(const std::string &path) {
  std::ifstream file(std::filesystem::u8path(path), std::ios::binary);
  return net::Bytes((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
}

// The one autosave of the folder.
std::string autosaveIn(const std::string &folder) {
  std::string found;
  for (const auto &entry : std::filesystem::directory_iterator(std::filesystem::u8path(folder))) {
    const std::string name = entry.path().filename().u8string();
    EOS_REQUIRE(entry.path().extension() != ".tmp" || std::filesystem::is_directory(entry.path()));
    if (name.rfind("network-", 0) == 0 && entry.path().extension() == ".eos") {
      EOS_REQUIRE(found.empty() && name.size() == std::string("network-.eos").size() + 16);
      found = entry.path().u8string();
    }
  }
  return found;
}

net::NetSave autosaved(const std::string &folder) {
  const auto save = net::readNetSave(bytesOf(autosaveIn(folder)));
  EOS_REQUIRE(save);
  return *save;
}

// Makes up to `count` accepted moves.
void makeMoves(Table &table, Player &player, std::mt19937 &random, unsigned count) {
  unsigned accepted = 0;
  for (unsigned n = 0; n < kAttempts && accepted < count; ++n) {
    const auto before = saved(player.play->game().state());
    player.apply(app::Intent{eos::game::Command{
        randomCommand(random, player.play->game().state(), player.ui.net.seat, false)}});
    if (saved(player.play->game().state()) != before)
      ++accepted;
    table.step();
  }
  EOS_REQUIRE(accepted > 0);
}

void endQuarter(Player &player) {
  player.ui.modal = fe::Modal::None;
  player.apply(app::Intent{eos::game::Command{eos::game::NextQuarter{}}});
}

bool inGame(const Player &player) {
  return player.play->playing() && player.ui.screen == fe::Screen::Gameplay;
}

// A game that survives its programs: the guest's and the host's are made again, a connection is
// lost, and quitting asks.
void resume(const std::string &folder, unsigned seed) {
  std::filesystem::remove_all(folder);
  const std::string hostFolder = folder + "/host";
  const std::string guestFolder = folder + "/guest";
  std::filesystem::create_directories(hostFolder);
  std::filesystem::create_directories(guestFolder);
  std::mt19937 random(seed);

  Table table;
  const auto add = [&](const NetPlayOptions &with) -> Player & {
    table.players.push_back(std::make_unique<Player>(with));
    table.step(); // reads the settings
    return *table.players.back();
  };
  const auto join = [&](Player &player,
                        const std::string &address,
                        const std::string &code,
                        const char *name = "Bob") {
    player.ui.screen = fe::Screen::Network;
    player.ui.net.name = name;
    player.ui.netRequests.push_back(fe::Join{address, code});
  };
  const auto addressOf = [](const Player &host) {
    return "127.0.0.1:" + std::to_string(host.play->port());
  };

  add(options(hostFolder, 0));
  Player *host = table.players[0].get();
  host->ui.net.name = "Ann";
  auto setup = netSetup(seed, 2, false);
  setup.players[0].name = "Ann";
  host->ui.netRequests.push_back(fe::OpenLobby{setup, 5});
  table.until([&] { return host->ui.net.phase == fe::NetPhase::Lobby; });
  EOS_REQUIRE(!host->ui.net.saved && host->ui.net.message.empty());
  add(options(guestFolder, host->play->lanPort()));
  Player *guest = table.players[1].get();
  join(*guest, addressOf(*host), host->ui.net.code);
  table.until([&] { return host->ui.net.seats[1].presence == fe::NetPresence::Here; });
  host->ui.netRequests.push_back(fe::StartGame{});
  table.until([&] { return inGame(*host) && inGame(*guest); });
  table.until([&] { return guest->ui.net.secondsLeft > 0; }); // the turn timer runs
  EOS_REQUIRE(autosaveIn(hostFolder).empty()); // nothing has settled

  // What the host decides about the guest's seat.
  host->ui.netRequests.push_back(fe::EndFor{1});
  table.until([&] { return guest->ui.net.seats[1].progress == fe::NetProgress::EndedByHost; });
  host->ui.netRequests.push_back(fe::WaitFor{1});
  table.until([&] { return guest->ui.net.seats[1].progress == fe::NetProgress::Playing; });
  host->ui.netRequests.push_back(fe::WaitFor{1});
  table.step();
  EOS_REQUIRE(host->ui.status == "That is not possible now.");

  // The autosave follows every settlement.
  for (std::uint32_t settled = 1; settled <= 2; ++settled) {
    endQuarter(*host);
    endQuarter(*guest);
    table.until([&] {
      return host->play->game().state().quarter == settled + 1 &&
          guest->play->game().state().quarter == settled + 1 && !autosaveIn(hostFolder).empty() &&
          autosaved(hostFolder).quartersSettled == settled;
    });
  }

  // The guest's program is closed in the middle of a quarter and started again.
  makeMoves(table, *guest, random, 5);
  const auto mine = saved(guest->play->game().state());
  table.players.pop_back();
  table.until([&] { return host->ui.net.seats[1].presence == fe::NetPresence::Away; });
  add(options(guestFolder, host->play->lanPort()));
  guest = table.players[1].get();
  EOS_REQUIRE(guest->ui.net.name == "Bob" && guest->ui.net.address == addressOf(*host));
  join(*guest, addressOf(*host), host->ui.net.code);
  table.until([&] { return inGame(*guest); });
  EOS_REQUIRE(guest->ui.net.seat == 1 && saved(guest->play->game().state()) == mine);

  // The connection is lost: the host, after a long stall, drops who it has not heard.
  table.now += net::limits::kSilentMs + 1;
  host->play->poll(host->ui, table.now);
  EOS_REQUIRE(host->play->active() && host->ui.net.seats[1].presence == fe::NetPresence::Away);
  table.until([&] { return guest->ui.net.message == "Connection lost. Trying again."; });
  EOS_REQUIRE(inGame(*guest) && guest->ui.status == "Connection lost. Trying again.");
  EOS_REQUIRE(saved(guest->play->game().state()) == mine);
  guest->apply(
      app::Intent{eos::game::Command{eos::game::RenameStation{guest->ui.net.seat, 0, "Gone"}}});
  EOS_REQUIRE(guest->ui.status == "Connection lost. Trying again.");
  table.now += 5000; // the next attempt
  table.until([&] { return guest->ui.status.empty(); });
  EOS_REQUIRE(inGame(*guest) && guest->ui.net.message.empty() && guest->ui.net.seat == 1);
  EOS_REQUIRE(saved(guest->play->game().state()) == mine);
  table.until([&] { return host->ui.net.seats[1].presence == fe::NetPresence::Here; });

  // Saving is the host's: the file is the network save.
  const auto byHand = host->play->save();
  EOS_REQUIRE(byHand && net::readNetSave(*byHand) && !guest->play->save());

  // Quitting asks; an autosave that cannot be written says so.
  const std::string file = autosaveIn(hostFolder);
  const std::string port = addressOf(*host);
  fe::requestQuit(host->ui);
  EOS_REQUIRE(host->ui.modal == fe::Modal::ConfirmLeave && !host->ui.quit);
  EOS_REQUIRE(host->play->active());
  fe::closeTopModal(host->ui, host->play->game());
  host->apply(app::Intent{app::Quit{}});
  EOS_REQUIRE(host->ui.modal == fe::Modal::ConfirmLeave);

  // The host leaves: the autosave has the quarter as it stands, so "It is saved." is true.
  fe::leaveNetworkGame(host->ui);
  EOS_REQUIRE(host->ui.quit);
  host->play->shutdown(host->ui);
  const auto kept = autosaved(hostFolder);
  EOS_REQUIRE(kept.quartersSettled == 2 && !kept.seats[1].moves.empty());
  table.until([&] { return !guest->play->active(); });
  EOS_REQUIRE(guest->ui.screen == fe::Screen::Network && !guest->ui.net.canRejoin);
  EOS_REQUIRE(guest->ui.net.message == "The host has ended the game.");
  table.players.erase(table.players.begin());

  // The host's program is started again and hosts the file.
  add(options(hostFolder, 0));
  host = table.players.back().get();
  host->ui.screen = fe::Screen::Network;
  host->ui.netRequests.push_back(fe::HostSaved{});
  table.step();
  EOS_REQUIRE(host->play->takeFileRequest() && !host->play->takeFileRequest());
  EOS_REQUIRE(host->play->openFile(host->ui, {1, 2, 3}) == NetPlay::Opened::kRefused);
  EOS_REQUIRE(host->ui.net.message == "That is not a saved network game.");
  EOS_REQUIRE(host->play->openFile(host->ui, {'E', 'O', 'S', 'N', 9}) == NetPlay::Opened::kRefused);
  EOS_REQUIRE(host->ui.net.message == "That saved network game cannot be read.");
  host->ui.screen = fe::Screen::Title; // "Load Game"
  EOS_REQUIRE(host->play->openFile(host->ui, {1, 2, 3}) == NetPlay::Opened::kNotNetwork);
  EOS_REQUIRE(host->play->openFile(host->ui, bytesOf(file)) == NetPlay::Opened::kLobby);
  table.until([&] { return host->ui.net.phase == fe::NetPhase::Lobby; });
  EOS_REQUIRE(host->ui.screen == fe::Screen::Lobby && host->ui.net.saved);

  // The guest has its token for this machine although the code is new; a newer token that
  // does not fit is tried first.
  {
    const std::string seats = guestFolder + "/seats.cfg";
    const net::Bytes before = bytesOf(seats);
    std::ofstream out(seats, std::ios::binary | std::ios::trunc);
    out << "0102030405060708 0102030405060708090a0b0c0d0e0f10 ZZZZZZ 127.0.0.1\nnonsense\n";
    out.write(reinterpret_cast<const char *>(before.data()), std::streamsize(before.size()));
  }
  // Without a token there is no seat for another name: both are taken.
  add(options("", host->play->lanPort()));
  join(*table.players.back(), addressOf(*host), host->ui.net.code, "Eve");
  table.until([&] { return !table.players.back()->ui.net.message.empty(); });
  EOS_REQUIRE(table.players.back()->ui.net.message.rfind("No open seat. ", 0) == 0);
  // The same person at another machine has the seat by name, and then at the first one again,
  // whose token is an old one now.
  table.players.back()->ui.net.message.clear();
  join(*table.players.back(), addressOf(*host), host->ui.net.code);
  table.until([&] { return table.players.back()->ui.screen == fe::Screen::Lobby; });
  EOS_REQUIRE(table.players.back()->ui.net.seat == 1);
  table.players.back()->ui.netRequests.push_back(fe::Leave{});
  table.until([&] { return host->ui.net.seats[1].presence == fe::NetPresence::Away; });
  table.players.pop_back();
  join(*guest, addressOf(*host), host->ui.net.code);
  table.until([&] { return host->ui.net.seats[1].presence == fe::NetPresence::Here; });
  table.until([&] { return guest->ui.screen == fe::Screen::Lobby; });
  EOS_REQUIRE(guest->ui.net.seat == 1);
  host->ui.netRequests.push_back(fe::StartGame{});
  table.until([&] { return inGame(*host) && inGame(*guest); });
  EOS_REQUIRE(saved(guest->play->game().state()) == mine);
  EOS_REQUIRE(host->play->game().state().quarter == 3);

  // A computer stands in, and the seat is waited for again or released.
  host->ui.netRequests.push_back(fe::StandIn{1});
  table.until([&] { return guest->ui.net.standIn; });
  host->ui.netRequests.push_back(fe::WaitFor{1});
  table.until([&] { return !guest->ui.net.standIn; });

  // An autosave that cannot be written shows in the status line.
  std::filesystem::create_directories(file + ".tmp");
  endQuarter(*guest);
  endQuarter(*host);
  table.until([&] { return host->ui.status.rfind("Autosave failed", 0) == 0; });
  std::filesystem::remove_all(file + ".tmp");

  // The host's program is gone without a word: the guest tries for 2 minutes, then "Rejoin".
  table.until([&] { return guest->play->game().state().quarter == 4; });
  table.players.erase(table.players.begin() + 1);
  guest = table.players[0].get();
  EOS_REQUIRE(inGame(*guest));
  table.until([&] { return guest->ui.net.message == "Connection lost. Trying again."; });
  table.now += 121000;
  table.until([&] { return !guest->play->active(); });
  EOS_REQUIRE(guest->ui.screen == fe::Screen::Network && guest->ui.net.canRejoin);
  guest->ui.net.message.clear();
  guest->ui.netRequests.push_back(fe::Rejoin{});
  // The attempt fails, and says so: nobody listens there any more.
  table.until([&] { return !guest->ui.net.message.empty() && !guest->play->active(); });
  table.step();
  EOS_REQUIRE(guest->ui.net.canRejoin && guest->ui.screen == fe::Screen::Network);

  table.players.clear();
  std::filesystem::remove_all(folder);
  std::cout << "resume: ok\n";
}

// One guest comes directly and one through a relay, which is ended and started again.
void relayed(const std::string &folder, unsigned seed) {
  std::filesystem::remove_all(folder);
  std::vector<std::string> folders;
  for (const char *name : {"host", "direct", "relayed"}) {
    folders.push_back(folder + "/" + name);
    std::filesystem::create_directories(folders.back());
  }
  std::ofstream(folders[0] + "/network.cfg", std::ios::binary) << "relaykey=" << kKey << "\n";
  std::mt19937 random(seed);

  Relay relay;
  relay.start();
  Table table;
  table.relay = &relay;
  const auto add = [&](const NetPlayOptions &with) -> Player & {
    table.players.push_back(std::make_unique<Player>(with));
    table.step(); // reads the settings
    return *table.players.back();
  };

  Player &host = add(options(folders[0], 0));
  // A key in the settings ticks the box.
  EOS_REQUIRE(host.ui.net.viaRelay && host.ui.net.relayKey == kKey);
  host.ui.net.name = "Ann";
  host.ui.net.relay = relay.name();
  auto setup = netSetup(seed, 3, false);
  setup.players[0].name = "Ann";
  host.ui.netRequests.push_back(fe::OpenLobby{setup, 0});
  const std::string line = "Relay " + relay.name() + ": ";
  const auto relayLine = [&](const std::string &state) {
    return !host.ui.net.reach.empty() && host.ui.net.reach.back() == line + state;
  };
  table.until([&] { return host.ui.net.phase == fe::NetPhase::Lobby && relayLine("open"); });
  const std::string code = host.ui.net.code;

  const auto join = [&](Player &player,
                        const char *name,
                        const std::string &address,
                        const std::string &with,
                        bool through) {
    player.ui.screen = fe::Screen::Network;
    player.ui.net.name = name;
    player.ui.netRequests.push_back(fe::Join{address, with, through});
  };
  Player &direct = add(options(folders[1], host.play->lanPort()));
  join(direct, "Bob", "127.0.0.1:" + std::to_string(host.play->port()), code, false);
  table.until([&] { return direct.ui.screen == fe::Screen::Lobby; });
  Player &through = add(options(folders[2], host.play->lanPort()));
  std::string wrong = code;
  wrong[0] = wrong[0] == 'A' ? 'B' : 'A';
  join(through, "Cyd", relay.name(), wrong, true);
  table.until([&] { return !through.ui.net.message.empty(); });
  EOS_REQUIRE(through.ui.net.message == "No game with this code." && !through.play->active());
  join(through, "Cyd", relay.name(), code, true);
  table.until([&] { return through.ui.screen == fe::Screen::Lobby; });
  EOS_REQUIRE(through.ui.net.seat == 2 && through.ui.net.relay == relay.name());
  table.until([&] { return host.ui.net.seats[2].presence == fe::NetPresence::Here; });

  host.ui.netRequests.push_back(fe::StartGame{});
  table.until([&] { return inGame(host) && inGame(direct) && inGame(through); });
  sameViews(table);

  for (unsigned n = 0; n < kQuarters; ++n) {
    const auto quarter = host.play->game().state().quarter;
    makeMoves(table, through, random, 5);
    makeMoves(table, direct, random, 5);
    makeMoves(table, host, random, 5);
    if (n == 1) {
      const auto mine = saved(through.play->game().state());
      relay.stop();
      table.until([&] {
        return through.ui.net.message == "Connection lost. Trying again." &&
            host.ui.net.seats[2].presence == fe::NetPresence::Away && !relayLine("open");
      });
      EOS_REQUIRE(inGame(through) && inGame(host) && inGame(direct));
      relay.start();
      table.now += 5000; // the host's next attempt
      table.until([&] { return relayLine("open"); });
      table.now += 10000; // the guest's
      table.until([&] { return through.ui.status.empty(); });
      table.until([&] { return host.ui.net.seats[2].presence == fe::NetPresence::Here; });
      EOS_REQUIRE(through.ui.net.seat == 2 && saved(through.play->game().state()) == mine);
      EOS_REQUIRE(direct.ui.net.message.empty());
    }
    endQuarter(through);
    endQuarter(direct);
    table.until([&] {
      return host.ui.net.seats[1].progress == fe::NetProgress::Ended &&
          host.ui.net.seats[2].progress == fe::NetProgress::Ended;
    });
    endQuarter(host);
    table.until([&] {
      return table.all([&](const Player &player) {
        return player.play->game().state().quarter == quarter + 1 && !player.ui.net.ended;
      });
    });
    sameViews(table);
  }

  // The settings keep the relay.
  const net::Bytes kept = bytesOf(folders[2] + "/network.cfg");
  EOS_REQUIRE(
      std::string(kept.begin(), kept.end()).find("relay=" + relay.name() + "\n") !=
      std::string::npos);

  // The seat is had again by the token, even under another name.
  const auto mine = saved(through.play->game().state());
  fe::leaveNetworkGame(through.ui);
  table.until([&] { return host.ui.net.seats[2].presence == fe::NetPresence::Away; });
  join(through, "Dee", relay.name(), code, true);
  table.until([&] { return inGame(through); });
  EOS_REQUIRE(through.ui.net.seat == 2 && saved(through.play->game().state()) == mine);
  // From another machine by the code and the name in the game.
  const std::string inTheGame = host.ui.net.seats[2].name;
  fe::leaveNetworkGame(through.ui);
  table.until([&] { return host.ui.net.seats[2].presence == fe::NetPresence::Away; });
  Player &elsewhere = add(options("", host.play->lanPort()));
  join(elsewhere, inTheGame.c_str(), relay.name(), code, true);
  table.until([&] { return inGame(elsewhere); });
  EOS_REQUIRE(elsewhere.ui.net.seat == 2 && saved(elsewhere.play->game().state()) == mine);

  // The host leaves: the goodbye goes out through the relay too.
  fe::leaveNetworkGame(host.ui);
  table.until([&] { return !elsewhere.play->active() && !direct.play->active(); });
  EOS_REQUIRE(elsewhere.ui.net.message == "The host has ended the game.");
  table.until([&] { return relay.core->games() == 0; });

  // The next day: the saved game is hosted again, by a new program with a new code. Behind a
  // relay a guest keeps no token for a new code, so it has its seat by its name.
  {
    Player &again = add(options(folders[0], 0));
    EOS_REQUIRE(again.ui.net.viaRelay && again.ui.net.relay == relay.name());
    again.ui.screen = fe::Screen::Network;
    EOS_REQUIRE(
        again.play->openFile(again.ui, bytesOf(autosaveIn(folders[0]))) == NetPlay::Opened::kLobby);
    table.until([&] {
      return again.ui.net.phase == fe::NetPhase::Lobby && !again.ui.net.reach.empty() &&
          again.ui.net.reach.back() == line + "open";
    });
    EOS_REQUIRE(again.ui.net.saved && again.ui.net.code != code);
    Player &back = add(options(folders[2], again.play->lanPort()));
    join(back, inTheGame.c_str(), relay.name(), again.ui.net.code, true);
    table.until([&] { return back.ui.screen == fe::Screen::Lobby; });
    EOS_REQUIRE(back.ui.net.seat == 2);
    again.ui.netRequests.push_back(fe::StartGame{});
    table.until([&] { return inGame(again) && inGame(back); });
    EOS_REQUIRE(saved(back.play->game().state()) == mine);
    fe::leaveNetworkGame(again.ui);
    table.until([&] { return !back.play->active() && relay.core->games() == 0; });
  }

  // A wrong key is told in the lobby, and the game is open without the relay.
  host.ui.screen = fe::Screen::Network;
  host.ui.net.relayKey = "ZZZZZZZZZZZZZZZZZZZZ";
  host.ui.netRequests.push_back(fe::OpenLobby{setup, 0});
  table.until([&] { return relayLine("Wrong relay key."); });
  EOS_REQUIRE(host.ui.net.phase == fe::NetPhase::Lobby);

  table.players.clear();
  relay.stop();
  std::filesystem::remove_all(folder);
  std::cout << "relay: ok\n";
}

// The host saves to a file of its own on the way out. Nobody is sent away before the file is
// written, and the file can be hosted again.
void saveAndLeave(const std::string &folder, unsigned seed) {
  std::filesystem::remove_all(folder);
  const std::string hostFolder = folder + "/host";
  std::filesystem::create_directories(hostFolder);
  const std::string chosen = folder + "/mine.eos";

  Table table;
  table.players.push_back(std::make_unique<Player>(options(hostFolder, 0)));
  Player &host = *table.players[0];
  table.step();
  host.ui.net.name = "Ann";
  auto setup = netSetup(seed, 2, false);
  setup.players[0].name = "Ann";
  host.ui.netRequests.push_back(fe::OpenLobby{setup, 0});
  table.until([&] { return host.ui.net.phase == fe::NetPhase::Lobby; });
  table.players.push_back(std::make_unique<Player>(options("", host.play->lanPort())));
  Player &guest = *table.players[1];
  guest.ui.screen = fe::Screen::Network;
  guest.ui.net.name = "Bob";
  guest.ui.netRequests.push_back(
      fe::Join{"127.0.0.1:" + std::to_string(host.play->port()), host.ui.net.code});
  table.until([&] { return host.ui.net.seats[1].presence == fe::NetPresence::Here; });
  host.ui.netRequests.push_back(fe::StartGame{});
  table.until([&] { return inGame(host) && inGame(guest); });

  // Cancelled: the guest is still there.
  fe::requestMainMenu(host.ui);
  EOS_REQUIRE(host.ui.modal == fe::Modal::ConfirmLeave);
  fe::beginSaveAndLeave(host.ui);
  fe::saveDialogDone(host.ui, fe::SaveDialog::Cancelled);
  for (int i = 0; i < 50; ++i)
    table.step();
  EOS_REQUIRE(
      inGame(host) && inGame(guest) && host.ui.net.seats[1].presence == fe::NetPresence::Here);

  // The game goes on while the file is chosen, and a new quarter leaves the prompt open.
  host.ui.modal = fe::Modal::None;
  fe::requestQuit(host.ui);
  fe::beginSaveAndLeave(host.ui);
  fe::openFilePrompt(host.ui, true, folder, {});
  host.apply(app::Intent{eos::game::Command{eos::game::NextQuarter{}}});
  endQuarter(guest);
  table.until([&] {
    return host.play->game().state().quarter == 2 && guest.play->game().state().quarter == 2;
  });
  EOS_REQUIRE(host.ui.modal == fe::Modal::FilePrompt && host.ui.leaveAfterSave && !host.ui.quit);

  const auto bytes = host.play->save();
  EOS_REQUIRE(host.play->maySave(host.ui) && bytes);
  std::ofstream(chosen, std::ios::binary)
      .write(reinterpret_cast<const char *>(bytes->data()), std::streamsize(bytes->size()));
  host.ui.modal = fe::Modal::None;
  fe::saveDialogDone(host.ui, fe::SaveDialog::Saved);
  EOS_REQUIRE(host.ui.quit && host.ui.screen == fe::Screen::Title);
  host.play->shutdown(host.ui);
  table.until([&] { return !guest.play->active(); });
  EOS_REQUIRE(guest.ui.net.message == "The host has ended the game.");
  EOS_REQUIRE(net::readNetSave(bytesOf(chosen)) && !autosaveIn(hostFolder).empty());

  table.players.clear();
  Player again(options(hostFolder, 0));
  again.play->poll(again.ui, 1);
  again.ui.screen = fe::Screen::Network;
  EOS_REQUIRE(again.play->openFile(again.ui, bytesOf(chosen)) == NetPlay::Opened::kLobby);
  std::filesystem::remove_all(folder);
  std::cout << "save and leave: ok\n";
}

} // namespace

int main(int, char **argv) {
  // Next to this program, so inside the build folder.
  const std::filesystem::path here = std::filesystem::absolute(argv[0]).parent_path();
  const std::string folder = (here / "n_play-settings").u8string();
  play(folder, 2, 3);
  play(folder, 3, 4);
  resume(folder, 5);
  relayed(folder, 6);
  saveAndLeave(folder, 7);
  std::cout << "n_play: ok\n";
  return 0;
}
