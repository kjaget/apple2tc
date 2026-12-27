// The pages of a network game (P17 T7), from made-up NetViews: what host and guest see and which
// request each key makes. Also in a window of 1024 x 640.
#include <algorithm>
#include <iostream>
#include <string>
#include <utility>
#include <variant>

#include "../data/generated/records.hpp"
#include "UiFixture.hpp"

namespace {

namespace fe = eos::frontend;
namespace app = eos::app;
namespace game = eos::game;
using eos::checks::Setting;
using fe::NetPhase;
using fe::NetPresence;
using fe::NetProgress;
using fe::NetSeat;
using fe::NetView;

struct NetFixture : eos::checks::UiFixture {
  Setting setting;

  explicit NetFixture(const Setting &how) : UiFixture(how), setting(how) {
    applies = false; // the network game does what the pages ask for
  }

  // Drawn as it is now, and all of it on the screen.
  bool shown(const std::string &label) {
    frames(2);
    ImVec2 lo, hi;
    return headless.bounds(label, lo, hi) && lo.x >= 0.0f && lo.y >= 0.0f &&
        hi.x <= static_cast<float>(setting.width) && hi.y <= static_cast<float>(setting.height);
  }
  bool absent(const std::string &label) {
    frames(2);
    return !drawn(label);
  }
  bool press(const std::string &label) {
    return shown(label) && click(label);
  }
  // A key that is there and cannot be pressed.
  bool greyed(const std::string &label) {
    return shown(label) && !enabled(label);
  }
  // Presses a field and types; the press marks what is there, so that the text takes its place.
  void fill(const std::string &field, const char *characters) {
    EOS_REQUIRE(press(field));
    ImGui::GetIO().AddInputCharactersUTF8(characters);
    frames(4);
    key(ImGuiKey_Enter);
  }
  // The one request that was made since the last call.
  template <class T>
  T request() {
    EOS_REQUIRE(ui.netRequests.size() == 1 && std::holds_alternative<T>(ui.netRequests.front()));
    const T value = std::get<T>(ui.netRequests.front());
    ui.netRequests.clear();
    return value;
  }
  // A game of Ann and Bob.
  void startGame() {
    start([](fe::UiState &state) {
      state.setup.players[0].name = "Ann";
      fe::setSlotType(state.setup, 1, game::PlayerKind::kHuman);
      state.setup.players[1].name = "Bob";
    });
  }
};

NetSeat
person(const char *name, NetPresence presence, NetProgress progress = NetProgress::Playing) {
  return NetSeat{game::PlayerKind::kHuman, name, presence, progress};
}

void checkNetworkPage(const Setting &setting) {
  NetFixture f(setting);
  EOS_REQUIRE(
      f.press("Network Game") && f.ui.screen == fe::Screen::Network && f.request<fe::Search>().on);
  for (const char *label :
       {"YOUR NAME",
        "Your name",
        "HOST",
        "JOIN",
        "Code",
        "GAMES ON THIS NETWORK",
        "None found.",
        "ADDRESS",
        "Address",
        "Messages and codes are not encrypted.",
        "Back"})
    EOS_REQUIRE(f.shown(label));
  EOS_REQUIRE(
      f.greyed("Host a new game") && f.greyed("Host a saved game") &&
      f.shown("Type your name to begin."));
  EOS_REQUIRE(f.absent("Rejoin") && f.absent("Leave"));

  // The fields take only what the messages allow.
  f.fill("Your name", "Ann\xc3\xa9 has a very long name");
  EOS_REQUIRE(f.ui.net.name == "Ann has a very lon" && f.ui.net.name.size() == 18);
  f.fill("Your name", "Ann");
  EOS_REQUIRE(
      f.ui.net.name == "Ann" && f.shown("Host a game, or type the code of one to join it."));
  f.fill("Code", "ab -c2#34xyz");
  EOS_REQUIRE(f.ui.net.joinCode == "ABC234" && fe::sanitizeCode("k7 m-9pqr") == "K7M9PQ");
  EOS_REQUIRE(f.shown("Type the address of the host and press Join.") && f.greyed("Join"));

  EOS_REQUIRE(f.press("Host a saved game"));
  f.request<fe::HostSaved>();

  f.fill("Address", "192.168.1.20 ");
  EOS_REQUIRE(f.ui.net.address == "192.168.1.20");
  // Games that were found. What they are called comes from the network, and so does their mission.
  f.ui.net.lanGames = {
      {"Cleo##x", "192.168.1.30", 0, 2, false},
      {"Dan", "192.168.1.31", 200, 0, true},
      {"Eve", "192.168.1.32", 3, 1, false}};
  const std::string cleo = "Cleo  x, 2 seats open##lan0", dan = "Dan, running##lan1",
                    eve = "Eve, 1 seat open##lan2";
  EOS_REQUIRE(f.shown("Pick a game in the list, or type its address.") && f.absent("None found."));
  EOS_REQUIRE(f.shown(cleo) && f.shown(std::string(eos::data::kGameStates[0].mission.name_text)));
  f.pointAt(cleo); // its address
  f.frames(3);
  EOS_REQUIRE(f.tip() && f.press(cleo));
  const auto join = f.request<fe::Join>();
  EOS_REQUIRE(join.address == "192.168.1.30" && join.code == "ABC234");
  EOS_REQUIRE(f.press(dan) && f.request<fe::Join>().address == "192.168.1.31");
  ImVec2 lo, hi; // the list scrolls where it has no room for all of them
  f.pointAt(cleo);
  for (int i = 0; i < 20 && !f.enabled(eve); ++i) {
    ImGui::GetIO().AddMouseWheelEvent(0, -1);
    f.frames(3);
  }
  EOS_REQUIRE(
      f.headless.bounds(eve, lo, hi) && f.click(eve) &&
      f.request<fe::Join>().address == "192.168.1.32");
  f.ui.net.lanGames.pop_back();
  f.ui.net.lanGames[1].openSeats = 1;
  EOS_REQUIRE(f.shown("Dan, running, 1 seat open##lan1"));
  f.ui.net.lanGames[1].update = fe::NetLanGame::Update::Ours;
  EOS_REQUIRE(f.shown("Dan, your game needs an update##lan1"));
  f.ui.net.lanGames[1].update = fe::NetLanGame::Update::Theirs;
  EOS_REQUIRE(f.shown("Dan, the host needs an update##lan1"));

  EOS_REQUIRE(f.press("Join"));
  const auto direct = f.request<fe::Join>();
  EOS_REQUIRE(direct.address == "192.168.1.20" && direct.code == "ABC234");
  f.ui.net.joinCode = "ABC";
  EOS_REQUIRE(f.greyed("Join") && f.greyed(cleo));

  f.ui.net.message = "The code is wrong.";
  f.ui.net.canRejoin = true;
  EOS_REQUIRE(f.shown("The code is wrong.") && f.press("Rejoin"));
  f.request<fe::Rejoin>();
  f.ui.net.message.clear();
  f.ui.net.phase = NetPhase::Connecting;
  EOS_REQUIRE(
      f.shown("Connecting...") && f.greyed("Back") && f.greyed("Host a new game") &&
      f.greyed("Rejoin") && f.greyed("Join"));
  EOS_REQUIRE(f.press("Leave"));
  f.request<fe::Leave>();
  f.ui.net.phase = NetPhase::Off;
  EOS_REQUIRE(f.press("Back") && !f.request<fe::Search>().on && f.ui.screen == fe::Screen::Title);
}

// The relay's fields: the host's box with name and key, and the guest's choice and name.
void checkRelay(const Setting &setting) {
  constexpr const char *kPlain =
      "Messages, code and key are not encrypted. The relay can read them.";
  constexpr const char *kKept = "The key is kept in a file as plain text.";
  constexpr const char *kOld = "Messages and codes are not encrypted.";
  NetFixture f(setting);
  fe::openNetwork(f.ui);
  f.ui.netRequests.clear();
  f.ui.net.name = "Ann";
  EOS_REQUIRE(f.shown("Also through a relay") && f.shown("Address##way") && f.shown("Relay##way"));
  EOS_REQUIRE(f.absent("Relay##host") && f.absent("Relay key##host") && f.absent("Relay##join"));
  EOS_REQUIRE(f.absent(kPlain) && f.absent(kKept) && f.shown(kOld));

  // Hosting: the box, the relay's name and the key.
  EOS_REQUIRE(f.press("Also through a relay") && f.ui.net.viaRelay);
  // The box's own words say what is not encrypted, so the old line goes.
  EOS_REQUIRE(f.shown(kPlain) && f.shown(kKept) && f.absent(kOld));
  f.fill("Relay##host", "relay.example.org:100 ");
  EOS_REQUIRE(f.ui.net.relay == "relay.example.org:100");
  f.fill("Relay key##host", "ABCD EFGH JKLM NPQR STUV");
  EOS_REQUIRE(f.ui.net.relayKey == "ABCDEFGHJKLMNPQRSTUV");
  EOS_REQUIRE(f.shown("Relay key##host") && f.shown("Host a new game") && f.ui.netRequests.empty());
  EOS_REQUIRE(f.press("Host a saved game"));
  f.request<fe::HostSaved>();

  // Joining: by address as before, or by the relay's name, which is the same setting.
  f.fill("Code", "ABC234");
  EOS_REQUIRE(f.press("Relay##way") && f.ui.net.joinRelay);
  EOS_REQUIRE(f.shown("Relay##join") && f.absent("Address") && f.shown("RELAY"));
  EOS_REQUIRE(f.shown("Join") && f.press("Join"));
  const auto through = f.request<fe::Join>();
  EOS_REQUIRE(through.relay && through.address == "relay.example.org:100");
  EOS_REQUIRE(through.code == "ABC234");
  f.ui.net.relay.clear();
  EOS_REQUIRE(f.greyed("Join") && f.shown("Type the relay's name and press Join."));
  EOS_REQUIRE(f.press("Address##way") && !f.ui.net.joinRelay && f.shown("Address"));
  f.fill("Address", "192.168.1.20");
  EOS_REQUIRE(f.press("Join") && !f.request<fe::Join>().relay);

  EOS_REQUIRE(f.press("Also through a relay") && !f.ui.net.viaRelay);
  EOS_REQUIRE(f.absent("Relay##host") && f.absent("Relay key##host"));
  EOS_REQUIRE(f.absent(kKept) && f.shown(kOld));

  // The lobby shows what the host layer says of the relay, and never the key.
  for (const char *state : {"connecting", "open", "Wrong relay key."}) {
    f.ui.screen = fe::Screen::Lobby;
    f.ui.net.phase = NetPhase::Lobby;
    f.ui.net.host = true;
    f.ui.net.code = "K7M9PQ";
    const std::string line = std::string("Relay relay.example.org: ") + state;
    f.ui.net.reach = {"On this network: 192.168.1.20, port 24642", line};
    EOS_REQUIRE(f.shown("K7M9PQ") && f.absent("Relay key##host"));
  }
}

// "Host a new game": the New Game form for a lobby.
void checkLobbyForm(const Setting &setting) {
  NetFixture f(setting);
  fe::openNetwork(f.ui);
  f.ui.netRequests.clear();
  f.ui.net.name = "Ann";
  EOS_REQUIRE(f.press("Host a new game"));
  EOS_REQUIRE(
      f.ui.screen == fe::Screen::NewGameSetup && f.ui.lobbyForm && f.ui.netRequests.empty() &&
      f.ui.setup.players[0].name == "Ann");
  EOS_REQUIRE(f.shown("Open lobby") && f.absent("Start"));
  EOS_REQUIRE(
      f.shown("Network games use the rebalanced rules.") &&
      f.absent("Rebalanced rules and modules"));
  EOS_REQUIRE(f.absent("Technology growth uses each technology's own spread"));
  EOS_REQUIRE(f.shown("TURN TIMER") && f.ui.net.timerMinutes == 0);
  for (const auto &[label, minutes] :
       {std::pair("2 min##timer", 2),
        std::pair("5 min##timer", 5),
        std::pair("10 min##timer", 10),
        std::pair("30 min##timer", 30),
        std::pair("Off##timer", 0),
        std::pair("15 min##timer", 15)})
    EOS_REQUIRE(f.press(label) && f.ui.net.timerMinutes == minutes);
  f.ui.setup.seed = 7;
  EOS_REQUIRE(f.press("Human##type2") && f.press("Open lobby"));
  const auto open = f.request<fe::OpenLobby>();
  EOS_REQUIRE(
      open.timerMinutes == 15 && open.setup.seed == 7 && open.setup.players[0].name == "Ann");
  EOS_REQUIRE(open.setup.players[1].kind == game::PlayerKind::kHuman && f.sent.empty());
  EOS_REQUIRE(f.press("Back") && f.ui.screen == fe::Screen::Network);
  fe::openNewGame(f.ui);
  EOS_REQUIRE(!f.ui.lobbyForm && f.shown("Start") && f.absent("TURN TIMER"));
}

void checkLobby(const Setting &setting) {
  for (const bool host : {true, false}) {
    NetFixture f(setting);
    f.ui.screen = fe::Screen::Lobby;
    NetView &net = f.ui.net;
    net.phase = NetPhase::Lobby;
    net.host = host;
    net.seat = host ? 0 : 1;
    net.code = "K7M9PQ";
    net.reach = {"On this network: 192.168.1.20, port 24642"};
    net.seats[0] = person("Ann", NetPresence::Here);
    net.seats[1] = person("Bob", NetPresence::Here);
    net.seats[2] = person("Player 3", NetPresence::Open);
    net.seats[3] = NetSeat{game::PlayerKind::kComputer, "Apple 4", NetPresence::Open, {}};
    for (const char *label :
         {"CODE OF THIS GAME",
          "K7M9PQ",
          "On this network: 192.168.1.20, port 24642",
          "Seat 3: Open, waits for a player",
          "Seat 4: Apple 4, computer",
          "Leave"})
      EOS_REQUIRE(f.shown(label));
    EOS_REQUIRE(f.shown(host ? "Seat 1: Ann, that is you" : "Seat 1: Ann, is here"));
    EOS_REQUIRE(f.shown(host ? "Seat 2: Bob, is here" : "Seat 2: Bob, that is you"));
    EOS_REQUIRE(
        f.absent("Release seat##1") && f.absent("Release seat##3") && f.absent("Release seat##4"));
    EOS_REQUIRE(f.shown("Release seat##2") == host && f.shown("Start") == host);

    // The code goes to the clipboard, and the key says so for a while.
    ImGui::SetClipboardText("");
    EOS_REQUIRE(
        f.press("Copy##code") && std::string(ImGui::GetClipboardText()) == "K7M9PQ" &&
        f.shown("Copied##code"));
    f.frames(130);
    EOS_REQUIRE(f.shown("Copy##code"));

    if (host) {
      EOS_REQUIRE(f.greyed("Start") && f.shown("One seat is still open."));
      EOS_REQUIRE(f.press("Release seat##2") && f.request<fe::Release>().seat == 1);
      net.saved = true; // a saved game starts with seats open
      EOS_REQUIRE(f.press("Start"));
      f.request<fe::StartGame>();
      net.saved = false;
      net.seats[2] = person("Cleo", NetPresence::Here);
      EOS_REQUIRE(f.shown("Everybody is here. Start when you are ready.") && f.press("Start"));
      f.request<fe::StartGame>();
      net.seats[1].presence = NetPresence::Away;
      EOS_REQUIRE(f.shown("Seat 2: Bob, is away"));
    } else {
      EOS_REQUIRE(f.shown("The host starts the game when everybody is here."));
    }
    net.message = "Bob has left.";
    EOS_REQUIRE(f.shown("Bob has left."));
    EOS_REQUIRE(f.press("Leave"));
    f.request<fe::Leave>();
    EOS_REQUIRE(f.ui.screen == fe::Screen::Title);
  }
}

// The bar and the foot of the game.
void checkBar(const Setting &setting) {
  { // a local game is as before, and its people take turns at the same screen
    NetFixture f(setting);
    f.startGame();
    EOS_REQUIRE(
        f.shown("Next Quarter") && f.shown("Save Game") && f.absent("Players") &&
        f.absent("End Quarter"));
    EOS_REQUIRE(f.press("##playerchip") && f.press("Bob##player1") && f.ui.player == 1);
    f.frames(2);
    EOS_REQUIRE(f.ui.player == 1);
  }
  for (const bool host : {true, false}) {
    NetFixture f(setting);
    f.startGame();
    NetView &net = f.ui.net;
    net.phase = NetPhase::Playing;
    net.host = host;
    net.seat = host ? 0 : 1;
    net.seats[0] = person("Ann", NetPresence::Here);
    net.seats[1] = person("Bob", NetPresence::Here);
    net.secondsLeft = 245;
    f.ui.player = host ? 1 : 0; // the other seat cannot be played
    for (const char *label :
         {host ? "Ann" : "Bob", "End Quarter", "Players", "News", "Encyclopedia", "4:05"})
      EOS_REQUIRE(f.shown(label));
    EOS_REQUIRE(f.ui.player == net.seat && f.absent("##playerchip") && f.absent("Next Quarter"));
    EOS_REQUIRE(f.shown("Save Game") == host);
    f.pointAt("Players"); // whose seat it is, and the time
    f.frames(3);
    EOS_REQUIRE(f.tip());
    net.secondsLeft = -1;
    EOS_REQUIRE(f.absent("4:05"));

    EOS_REQUIRE(
        f.press("End Quarter") && f.ui.modal == fe::Modal::ConfirmQuarter &&
        f.shown("End this quarter?") && f.sent.empty());
    EOS_REQUIRE(f.press("Cancel") && f.ui.modal == fe::Modal::None && f.sent.empty());
    EOS_REQUIRE(f.press("End Quarter") && f.press("Yes"));
    EOS_REQUIRE(f.sent.size() == 1 && std::holds_alternative<game::Command>(f.sent.front().intent));
    EOS_REQUIRE(f.ui.modal == fe::Modal::Players && f.ui.netRequests.empty());
    EOS_REQUIRE(f.press("Close") && f.ui.modal == fe::Modal::None);
    net.ended = true;
    EOS_REQUIRE(f.greyed("End Quarter") && f.press("Players") && f.press("Take back"));
    f.request<fe::TakeBack>();
    net.ended = false;
    net.standIn = true;
    EOS_REQUIRE(f.press("Take back"));
    f.request<fe::TakeBack>();
    EOS_REQUIRE(f.press("Close") && f.greyed("End Quarter"));
    net.standIn = false;
    EOS_REQUIRE(f.press("Players") && f.absent("Take back"));
  }
}

void checkPlayers(const Setting &setting) {
  const std::pair<NetSeat, const char *> states[] = {
      {person("Bob", NetPresence::Here), "Bob: playing"},
      {person("Bob", NetPresence::Here, NetProgress::Ended), "Bob: has ended"},
      {person("Bob", NetPresence::Away), "Bob: away"},
      {person("Bob", NetPresence::Here, NetProgress::EndedByHost), "Bob: ended by the host"},
      {person("Bob", NetPresence::Away, NetProgress::ComputerStands), "Bob: a computer stands in"}};
  constexpr const char *kKeys[] = {
      "End with moves so far", "Computer plays", "Wait for them", "Release seat"};
  for (const bool host : {true, false}) {
    NetFixture f(setting);
    f.startGame();
    NetView &net = f.ui.net;
    net.phase = NetPhase::Playing;
    net.host = host;
    net.seat = host ? 0 : 1;
    f.ui.modal = fe::Modal::Players;
    f.frames(6);
    const std::size_t own = host ? 0 : 1, other = host ? 1 : 0;
    net.seats[own] = person("Me", NetPresence::Here);
    for (const auto &[seat, text] : states) {
      net.seats[other] = seat;
      f.frames(6);
      EOS_REQUIRE(f.shown(text) && f.shown("Me: playing") && f.shown("Close"));
      EOS_REQUIRE(f.shown(
          seat.progress == NetProgress::Playing ? "0 of 2 are ready." : "1 of 2 is ready."));
      for (const std::string key : kKeys) {
        EOS_REQUIRE(f.shown(key + "##" + std::to_string(other + 1)) == host);
        EOS_REQUIRE(f.absent(key + "##" + std::to_string(own + 1)));
      }
    }
    net.seats[own].progress = NetProgress::Ended;
    EOS_REQUIRE(f.shown("Everybody is ready."));
    EOS_REQUIRE(f.absent("Copy##code"));
    net.code = "K7M9PQ"; // who comes later needs it
    f.frames(6);
    EOS_REQUIRE(f.shown("K7M9PQ") && f.press("Copy##code"));
    EOS_REQUIRE(std::string(ImGui::GetClipboardText()) == "K7M9PQ");
    if (!host)
      continue;
    net.seats[1] = person("Bob", NetPresence::Here);
    EOS_REQUIRE(f.greyed("Wait for them##2"));
    EOS_REQUIRE(f.press("End with moves so far##2") && f.request<fe::EndFor>().seat == 1);
    EOS_REQUIRE(f.press("Computer plays##2") && f.request<fe::StandIn>().seat == 1);
    EOS_REQUIRE(f.press("Release seat##2") && f.request<fe::Release>().seat == 1);
    net.seats[1].progress = NetProgress::EndedByHost;
    EOS_REQUIRE(f.greyed("End with moves so far##2"));
    EOS_REQUIRE(f.press("Wait for them##2") && f.request<fe::WaitFor>().seat == 1);
    net.seats[1].progress = NetProgress::ComputerStands;
    EOS_REQUIRE(f.greyed("Computer plays##2"));
    net.seats[1].presence = NetPresence::Open;
    EOS_REQUIRE(f.greyed("Release seat##2") && f.sent.empty());
  }
}

// Leaving after the mission, from the foot and by closing the window: all ask first. The host can
// save to a file of its own on the way.
void checkLeave(const Setting &setting) {
  for (const bool host : {true, false}) {
    NetFixture f(setting);
    f.startGame();
    for (int quarter = 0; quarter < 200 && f.game().phase() != game::Phase::kMissionEnd; ++quarter)
      EOS_REQUIRE(f.session.apply(fe::nextQuarter()).accepted);
    EOS_REQUIRE(f.game().phase() == game::Phase::kMissionEnd);
    f.ui.net.phase = NetPhase::Playing;
    f.ui.net.host = host;
    f.ui.net.seat = host ? 0 : 1;
    f.ui.tab = fe::Tab::Standings;
    EOS_REQUIRE(f.shown("Restart mission") == host);

    EOS_REQUIRE(
        f.press("Main Menu##result") && f.ui.modal == fe::Modal::ConfirmLeave &&
        f.shown("Leave the network game?"));
    EOS_REQUIRE(f.shown("This ends the game for everybody.") == host);
    EOS_REQUIRE(
        f.shown("It is saved by itself. Save and Leave also saves it to a file you choose.") ==
        host);
    EOS_REQUIRE(f.shown("Save and Leave") == host && f.shown("Leave") && f.shown("Cancel"));
    EOS_REQUIRE(
        f.shown(
            "The others play on. Join again with the same address and code, and you have your seat back.") ==
        !host);
    EOS_REQUIRE(
        f.sent.empty() && f.press("Cancel") && f.ui.modal == fe::Modal::None &&
        f.ui.netRequests.empty());
    if (host) {
      // Nobody is sent away before the file is written, and a cancelled file sends nobody away.
      for (const auto result : {fe::SaveDialog::Cancelled, fe::SaveDialog::Saved}) {
        const auto asked = f.sent.size();
        EOS_REQUIRE(f.press("Main Menu##foot") && f.press("Save and Leave"));
        EOS_REQUIRE(
            f.sent.size() == asked + 1 &&
            std::holds_alternative<fe::SaveRequested>(f.sent.back().intent));
        EOS_REQUIRE(
            f.ui.leaveAfterSave && f.ui.modal == fe::Modal::None && f.ui.netRequests.empty() &&
            f.ui.screen == fe::Screen::Gameplay);
        fe::saveDialogDone(f.ui, result);
        EOS_REQUIRE(!f.ui.leaveAfterSave);
        if (result == fe::SaveDialog::Cancelled)
          EOS_REQUIRE(f.ui.netRequests.empty() && f.ui.screen == fe::Screen::Gameplay);
      }
      f.request<fe::Leave>();
      EOS_REQUIRE(f.ui.screen == fe::Screen::Title && !f.ui.quit);
      f.ui.screen = fe::Screen::Gameplay;
      f.frames(6);
    }
    EOS_REQUIRE(f.press("Main Menu##foot") && f.press("Leave"));
    f.request<fe::Leave>();
    EOS_REQUIRE(f.ui.screen == fe::Screen::Title && !f.ui.quit);

    f.ui.screen = fe::Screen::Gameplay; // closing the window asks the same
    fe::requestQuit(f.ui);
    f.frames(6);
    EOS_REQUIRE(f.ui.modal == fe::Modal::ConfirmLeave && !f.ui.quit && f.press("Leave"));
    f.request<fe::Leave>();
    EOS_REQUIRE(f.ui.quit);
  }
}

// The same game with the station records in the reverse order, as another state may have them.
void reverseStations(app::GameSession &session) {
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, session.save().blob)));
  std::reverse(state.stations.begin(), state.stations.end());
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(session.load(saved.blob).accepted);
}

void checkTurnStart() {
  NetFixture f(Setting{});
  f.startGame();
  app::GameSession after;
  EOS_REQUIRE(after.load(f.session.save().blob).accepted);
  reverseStations(after);
  const auto &old = f.game().state().stations;
  const auto &now = after.game().state().stations;
  EOS_REQUIRE(old.size() >= 2 && now.size() == old.size() && !(old[0].id == now[0].id));

  f.ui.net.seat = 1;
  for (const auto why : {fe::TurnStartWhy::NextQuarter, fe::TurnStartWhy::CatchingUp}) {
    f.ui.station = 0;
    f.ui.renameStation = 0;
    f.ui.useMenuCell = 7;
    f.ui.stationsBeforeLaunch = 1;
    f.ui.cell = 500;
    f.ui.flight = 99;
    f.ui.partner = 9;
    f.ui.activity = 77;
    f.ui.newsItem = 9;
    f.ui.tab = fe::Tab::Commerce;
    f.ui.modal = fe::Modal::None;
    fe::afterTurnStart(f.ui, why, f.game(), after.game());
    EOS_REQUIRE(now[f.ui.station].id == old[0].id && now[f.ui.renameStation].id == old[0].id);
    EOS_REQUIRE(
        f.ui.player == 1 && f.ui.cell == fe::UiState::kNoCell && f.ui.flight == 0 &&
        f.ui.partner < 4);
    EOS_REQUIRE(!f.ui.useMenuCell && !f.ui.stationsBeforeLaunch && f.ui.activity == 0);
    EOS_REQUIRE(f.ui.newsItem == (why == fe::TurnStartWhy::NextQuarter ? 0 : 9));
    EOS_REQUIRE(f.ui.tab == fe::Tab::Commerce);
    EOS_REQUIRE(
        f.ui.modal == (why == fe::TurnStartWhy::NextQuarter ? fe::Modal::News : fe::Modal::None));
  }
  // What is no longer there: the station whose name was being changed, and the page of a rule.
  f.ui.modal = fe::Modal::None;
  f.ui.renameStation = 99;
  f.ui.tab = fe::Tab::Shuttles;
  EOS_REQUIRE(!fe::shuttlesTabShown(after.game()));
  fe::afterTurnStart(f.ui, fe::TurnStartWhy::CatchingUp, f.game(), after.game());
  EOS_REQUIRE(f.ui.renameStation == f.ui.station && f.ui.tab == fe::Tab::Stations);
  for (const auto why : {fe::TurnStartWhy::NewGame, fe::TurnStartWhy::Restart}) {
    f.ui.screen = fe::Screen::Lobby;
    fe::afterTurnStart(f.ui, why, f.game(), after.game());
    EOS_REQUIRE(f.ui.screen == fe::Screen::Gameplay && f.ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(f.ui.player == 1 && now[f.ui.station].owner == 1 && f.ui.tab == fe::Tab::Stations);
  }
  // Rejoining: into the game, nothing opens.
  f.ui.screen = fe::Screen::Network;
  fe::afterTurnStart(f.ui, fe::TurnStartWhy::CatchingUp, f.game(), after.game());
  EOS_REQUIRE(f.ui.screen == fe::Screen::Gameplay && f.ui.modal == fe::Modal::None);

  // The mission's end shows Standings.
  for (int quarter = 0; quarter < 200 && after.game().phase() != game::Phase::kMissionEnd;
       ++quarter)
    EOS_REQUIRE(after.apply(fe::nextQuarter()).accepted);
  fe::afterTurnStart(f.ui, fe::TurnStartWhy::NextQuarter, f.game(), after.game());
  EOS_REQUIRE(f.ui.tab == fe::Tab::Standings && f.ui.modal == fe::Modal::None);

  // The host plays on: the turn begins with the news. Later turns are caught up with as before.
  app::GameSession on;
  EOS_REQUIRE(on.load(after.save().blob).accepted);
  EOS_REQUIRE(on.apply(app::Intent{app::PlayOn{}}).accepted);
  fe::afterTurnStart(f.ui, fe::TurnStartWhy::CatchingUp, after.game(), on.game());
  EOS_REQUIRE(f.ui.tab == fe::Tab::Stations && f.ui.modal == fe::Modal::News);
  f.ui.tab = fe::Tab::Commerce;
  f.ui.modal = fe::Modal::None;
  fe::afterTurnStart(f.ui, fe::TurnStartWhy::CatchingUp, on.game(), on.game());
  EOS_REQUIRE(f.ui.tab == fe::Tab::Commerce && f.ui.modal == fe::Modal::None);
}

void checkAll(const Setting &setting) {
  checkNetworkPage(setting);
  checkRelay(setting);
  checkLobbyForm(setting);
  checkLobby(setting);
  checkBar(setting);
  checkPlayers(setting);
  checkLeave(setting);
}

} // namespace

int main() {
  checkTurnStart();
  eos::checks::inEverySetting(checkAll);
  std::cout << "Open, 1024 x 640" << std::endl;
  checkAll(Setting{eos::skin::View::kOpen, 1024, 640});
  std::cout << "ui_network passed\n";
  return 0;
}
