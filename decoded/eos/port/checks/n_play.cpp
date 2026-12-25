// The program's network layer (P17 T8): two and three NetPlay objects over 127.0.0.1, driven as
// the screens drive them, from the lobby through 4 quarters, then leaving.
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "../frontend/host/NetPlay.hpp"
#include "../net/SeatView.hpp"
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

struct Table {
  std::vector<std::unique_ptr<Player>> players;
  std::uint64_t now{1000};

  void step() {
    ++now;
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
  const auto save = table.players[0]->play->save();
  EOS_REQUIRE(save && static_cast<bool>(*save));
  eos::state::GameState full;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(full, save->blob)));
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

} // namespace

int main(int, char **argv) {
  // Next to this program, so inside the build folder.
  const std::filesystem::path here = std::filesystem::absolute(argv[0]).parent_path();
  const std::string folder = (here / "n_play-settings").u8string();
  play(folder, 2, 3);
  play(folder, 3, 4);
  std::cout << "n_play: ok\n";
  return 0;
}
