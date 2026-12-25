// The screens of a network game (P17 T7), from made-up NetViews: what host and guest see and
// which request each button makes, at 1280 x 720 and 1024 x 640.
#include <algorithm>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "imgui.h"

#include "../app/GameSession.hpp"
#include "../data/generated/records.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/host/Frame.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../state/State.hpp"
#include "Require.hpp"

namespace {

using namespace eos::frontend;
namespace app = eos::app;
namespace game = eos::game;

struct Rig {
  eos::imgui::Headless gui;
  int width, height;
  app::GameSession session;
  UiState ui;
  std::vector<Intent> emitted; // the screens' intents; none is applied here

  Rig(int w, int h) : gui(w, h), width(w), height(h) {}

  void frames(int n) {
    for (int i = 0; i < n; ++i) {
      Intents out;
      gui.frame([&] { host::drawFrame(session.game(), ui, out); });
      for (const auto &intent : out.list)
        emitted.push_back(intent);
    }
  }
  bool drawn(const std::string &label) {
    frames(2);
    return gui.drawn(label);
  }
  // Drawn, and all of it on the display.
  bool shown(const std::string &label) {
    frames(2);
    ImVec2 lo, hi;
    return gui.bounds(label, lo, hi) && lo.x >= 0.0f && lo.y >= 0.0f &&
        hi.x <= static_cast<float>(width) && hi.y <= static_cast<float>(height);
  }
  bool click(const std::string &label) {
    if (!shown(label) || !gui.click(label))
      return false;
    frames(4);
    return true;
  }
  // A button that is there and greyed.
  bool greyed(const std::string &label) {
    return shown(label) && !gui.click(label);
  }
  // Clicks a text field and types; AutoSelectAll makes the text replace the old one.
  void type(const std::string &field, const char *text) {
    EOS_REQUIRE(click(field));
    ImGui::GetIO().AddInputCharactersUTF8(text);
    frames(4);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter, true);
    frames(1);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Enter, false);
    frames(2);
  }
  // The one request made since the last call.
  template <class T>
  T request() {
    EOS_REQUIRE(ui.netRequests.size() == 1);
    EOS_REQUIRE(std::holds_alternative<T>(ui.netRequests.front()));
    const T value = std::get<T>(ui.netRequests.front());
    ui.netRequests.clear();
    return value;
  }
  void startGame() {
    openNewGame(ui);
    ui.setup.seed = 0;
    ui.setup.players[0].name = "Ann";
    setSlotType(ui.setup, 1, game::PlayerKind::kHuman);
    ui.setup.players[1].name = "Bob";
    Intents out;
    out.list.push_back(setupGameOf(ui.setup));
    afterOutcomes(ui, session.apply(out), session.game());
    ui.modal = Modal::None;
  }
};

NetSeat
person(const char *name, NetPresence presence, NetProgress progress = NetProgress::Playing) {
  return NetSeat{game::PlayerKind::kHuman, name, presence, progress};
}

void check_network_screen(int w, int h) {
  Rig r(w, h);
  EOS_REQUIRE(r.click("Network Game"));
  EOS_REQUIRE(r.ui.screen == Screen::Network);
  EOS_REQUIRE(r.request<Search>().on);
  for (const char *label :
       {"Your name",
        "Join",
        "Games on this network",
        "None found.",
        "Code",
        "Address",
        "Messages and codes are not encrypted.",
        "Back"})
    EOS_REQUIRE(r.shown(label));
  EOS_REQUIRE(r.greyed("Host a new game") && r.greyed("Host a saved game"));
  EOS_REQUIRE(!r.drawn("Rejoin") && !r.drawn("Leave"));

  // The fields take only what the messages allow.
  r.type("Your name", "Ann\xc3\xa9 has a very long name");
  EOS_REQUIRE(r.ui.net.name == "Ann has a very lon" && r.ui.net.name.size() == 18);
  r.type("Your name", "Ann");
  EOS_REQUIRE(r.ui.net.name == "Ann");
  r.type("Code", "ab -c2#34xyz");
  EOS_REQUIRE(r.ui.net.joinCode == "ABC234");
  EOS_REQUIRE(sanitizeCode("k7 m-9pqr") == "K7M9PQ");

  EOS_REQUIRE(r.click("Host a saved game"));
  r.request<HostSaved>();

  r.type("Address", "192.168.1.20 ");
  EOS_REQUIRE(r.ui.net.address == "192.168.1.20");
  r.ui.net.lanGames = {
      {"Cleo##x", "192.168.1.30", 0, 2, false}, {"Dan", "192.168.1.31", 200, 0, true}};
  const std::string mission(eos::data::kGameStates[0].mission.name_text);
  const std::string cleo = "Cleo  x (192.168.1.30), " + mission + ", open seats: 2##lan0";
  const std::string dan = "Dan (192.168.1.31), open seats: 0, running##lan1";
  EOS_REQUIRE(r.click(cleo));
  const auto join = r.request<Join>();
  EOS_REQUIRE(join.address == "192.168.1.30" && join.code == "ABC234");
  EOS_REQUIRE(r.click(dan));
  EOS_REQUIRE(r.request<Join>().address == "192.168.1.31");

  // "Join" is both the heading and the button: the button is the clickable one.
  EOS_REQUIRE(r.click("Join"));
  const auto direct = r.request<Join>();
  EOS_REQUIRE(direct.address == "192.168.1.20" && direct.code == "ABC234");
  r.ui.net.joinCode = "ABC";
  EOS_REQUIRE(r.greyed("Join") && r.greyed(cleo));

  r.ui.net.message = "The code is wrong.";
  r.ui.net.canRejoin = true;
  EOS_REQUIRE(r.shown("The code is wrong."));
  EOS_REQUIRE(r.click("Rejoin"));
  r.request<Rejoin>();
  r.ui.net.phase = NetPhase::Connecting;
  EOS_REQUIRE(r.shown("Connecting...") && r.greyed("Back") && r.greyed("Host a new game"));
  EOS_REQUIRE(r.click("Leave"));
  r.request<Leave>();
  r.ui.net.phase = NetPhase::Off;
  EOS_REQUIRE(r.click("Back"));
  EOS_REQUIRE(!r.request<Search>().on && r.ui.screen == Screen::Title);
}

void check_lobby_form(int w, int h) {
  Rig r(w, h);
  openNetwork(r.ui);
  r.ui.netRequests.clear();
  r.ui.net.name = "Ann";
  EOS_REQUIRE(r.click("Host a new game"));
  EOS_REQUIRE(r.ui.screen == Screen::NewGameSetup && r.ui.lobbyForm && r.ui.netRequests.empty());
  EOS_REQUIRE(r.ui.setup.players[0].name == "Ann");
  EOS_REQUIRE(r.shown("Open lobby") && !r.drawn("Start"));
  EOS_REQUIRE(r.drawn("Network games use the rebalanced rules."));
  EOS_REQUIRE(!r.drawn("Rebalanced rules and modules"));
  EOS_REQUIRE(!r.drawn("Technology growth uses each technology's own spread"));
  EOS_REQUIRE(r.drawn("Turn timer") && r.ui.net.timerMinutes == 0);
  for (const char *label :
       {"Off##timer",
        "2 min##timer",
        "5 min##timer",
        "10 min##timer",
        "15 min##timer",
        "30 min##timer"})
    EOS_REQUIRE(r.drawn(label));
  r.ui.net.timerMinutes = 15;
  r.ui.setup.seed = 7;
  setSlotType(r.ui.setup, 1, game::PlayerKind::kHuman);
  EOS_REQUIRE(r.click("Open lobby"));
  const auto open = r.request<OpenLobby>();
  EOS_REQUIRE(open.timerMinutes == 15 && open.setup.seed == 7);
  EOS_REQUIRE(open.setup.players[0].name == "Ann");
  EOS_REQUIRE(open.setup.players[1].kind == game::PlayerKind::kHuman);
  EOS_REQUIRE(r.emitted.empty());
  EOS_REQUIRE(r.click("Back"));
  EOS_REQUIRE(r.ui.screen == Screen::Network);
  openNewGame(r.ui);
  EOS_REQUIRE(!r.ui.lobbyForm && r.shown("Start") && !r.drawn("Turn timer"));
}

void check_lobby(int w, int h) {
  for (const bool host : {true, false}) {
    Rig r(w, h);
    r.ui.screen = Screen::Lobby;
    NetView &net = r.ui.net;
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
         {"K7M9PQ",
          "On this network: 192.168.1.20, port 24642",
          "Slot 1: Ann is here",
          "Slot 2: Bob is here",
          "Slot 3: open",
          "Slot 4: Apple 4 (computer)",
          "Leave"})
      EOS_REQUIRE(r.shown(label));
    EOS_REQUIRE(!r.drawn("Release seat##1") && !r.drawn("Release seat##3"));
    EOS_REQUIRE(r.drawn("Release seat##2") == host);
    EOS_REQUIRE(r.drawn("Start") == host);
    if (host) {
      EOS_REQUIRE(r.greyed("Start"));
      EOS_REQUIRE(r.click("Release seat##2"));
      EOS_REQUIRE(r.request<Release>().seat == 1);
      net.saved = true; // a saved game starts with seats open
      EOS_REQUIRE(r.click("Start"));
      r.request<StartGame>();
      net.saved = false;
      net.seats[2] = person("Cleo", NetPresence::Here);
      EOS_REQUIRE(r.click("Start"));
      r.request<StartGame>();
    }
    EOS_REQUIRE(r.click("Leave"));
    r.request<Leave>();
    EOS_REQUIRE(r.ui.screen == Screen::Title);
  }
}

void check_top_bar(int w, int h) {
  { // a local game is as before
    Rig r(w, h);
    r.startGame();
    EOS_REQUIRE(r.shown("Next Quarter") && r.shown("Save Game"));
    EOS_REQUIRE(!r.drawn("Players") && !r.drawn("End Quarter") && !r.drawn("Ann"));
    r.ui.player = 1;
    r.frames(2);
    EOS_REQUIRE(r.ui.player == 1);
  }
  for (const bool host : {true, false}) {
    Rig r(w, h);
    r.startGame();
    NetView &net = r.ui.net;
    net.phase = NetPhase::Playing;
    net.host = host;
    net.seat = host ? 0 : 1;
    net.seats[0] = person("Ann", NetPresence::Here);
    net.seats[1] = person("Bob", NetPresence::Here);
    net.secondsLeft = 245;
    const char *own = host ? "Ann" : "Bob";
    r.ui.player = host ? 1 : 0; // the other seat cannot be played
    for (const char *label :
         {own, "End Quarter", "Players", "News", "Encyclopedia", "Time left 4:05"})
      EOS_REQUIRE(r.shown(label));
    EOS_REQUIRE(r.ui.player == net.seat);
    EOS_REQUIRE(!r.drawn("Next Quarter"));
    EOS_REQUIRE(r.drawn("Save Game") == host);
    if (host)
      EOS_REQUIRE(r.shown("Save Game"));

    EOS_REQUIRE(r.click("End Quarter"));
    EOS_REQUIRE(r.ui.modal == Modal::ConfirmQuarter && r.shown("End this quarter?"));
    EOS_REQUIRE(r.emitted.empty());
    EOS_REQUIRE(r.click("Yes"));
    EOS_REQUIRE(r.emitted.size() == 1 && std::holds_alternative<game::Command>(r.emitted[0]));
    EOS_REQUIRE(r.ui.modal == Modal::Players && r.shown("Close"));
    EOS_REQUIRE(r.ui.netRequests.empty());
    EOS_REQUIRE(r.click("Close"));
    EOS_REQUIRE(r.ui.modal == Modal::None);
    net.ended = true;
    EOS_REQUIRE(r.greyed("End Quarter"));
    EOS_REQUIRE(r.click("Players"));
    EOS_REQUIRE(r.click("Take back"));
    r.request<TakeBack>();
    net.ended = false;
    net.standIn = true;
    EOS_REQUIRE(r.click("Take back"));
    r.request<TakeBack>();
    net.standIn = false;
    EOS_REQUIRE(!r.drawn("Take back"));
  }
}

void check_players(int w, int h) {
  const std::pair<NetSeat, const char *> states[] = {
      {person("Bob", NetPresence::Here), "Bob: playing"},
      {person("Bob", NetPresence::Here, NetProgress::Ended), "Bob: has ended"},
      {person("Bob", NetPresence::Away), "Bob: away"},
      {person("Bob", NetPresence::Here, NetProgress::EndedByHost), "Bob: ended by the host"},
      {person("Bob", NetPresence::Away, NetProgress::ComputerStands), "Bob: a computer stands in"}};
  for (const bool host : {true, false}) {
    Rig r(w, h);
    r.startGame();
    r.ui.net.phase = NetPhase::Playing;
    r.ui.net.host = host;
    r.ui.net.seat = host ? 0 : 1;
    r.ui.modal = Modal::Players;
    r.ui.net.seats[host ? 0 : 1] = person("Me", NetPresence::Here);
    for (const auto &[seat, text] : states) {
      r.ui.net.seats[host ? 1 : 0] = seat;
      EOS_REQUIRE(r.shown(text) && r.shown("Me: playing") && r.shown("Close"));
      const std::string tag = host ? "##2" : "##1";
      for (const char *button :
           {"End with moves so far", "Computer plays", "Wait for them", "Release seat"})
        EOS_REQUIRE(r.drawn(button + tag) == host);
      EOS_REQUIRE(!r.drawn("End with moves so far##1") || !host);
    }
    if (!host)
      continue;
    r.ui.net.seats[1] = person("Bob", NetPresence::Here);
    EOS_REQUIRE(r.greyed("Wait for them##2"));
    EOS_REQUIRE(r.click("End with moves so far##2"));
    EOS_REQUIRE(r.request<EndFor>().seat == 1);
    EOS_REQUIRE(r.click("Computer plays##2"));
    EOS_REQUIRE(r.request<StandIn>().seat == 1);
    EOS_REQUIRE(r.click("Release seat##2"));
    EOS_REQUIRE(r.request<Release>().seat == 1);
    r.ui.net.seats[1].progress = NetProgress::EndedByHost;
    EOS_REQUIRE(r.greyed("End with moves so far##2"));
    EOS_REQUIRE(r.click("Wait for them##2"));
    EOS_REQUIRE(r.request<WaitFor>().seat == 1);
    EOS_REQUIRE(r.emitted.empty());
  }
}

void check_leave(int w, int h) {
  for (const bool host : {true, false}) {
    Rig r(w, h);
    r.startGame();
    for (int q = 0; q < 200 && r.session.game().phase() != game::Phase::kMissionEnd; ++q)
      EOS_REQUIRE(r.session.apply(nextQuarter()).accepted);
    EOS_REQUIRE(r.session.game().phase() == game::Phase::kMissionEnd);
    r.ui.net.phase = NetPhase::Playing;
    r.ui.net.host = host;
    r.ui.net.seat = host ? 0 : 1;
    r.ui.tab = Tab::Standings;
    EOS_REQUIRE(r.drawn("Restart mission") == host);
    const std::string warning = "This ends the game for everybody. It is saved.";

    EOS_REQUIRE(r.click("Title"));
    EOS_REQUIRE(r.ui.modal == Modal::ConfirmLeave && r.shown("Leave the network game?"));
    EOS_REQUIRE(r.drawn(warning) == host);
    EOS_REQUIRE(r.emitted.empty());
    EOS_REQUIRE(r.click("Cancel"));
    EOS_REQUIRE(r.ui.modal == Modal::None && r.ui.netRequests.empty());
    EOS_REQUIRE(r.click("Title"));
    EOS_REQUIRE(r.click("Leave"));
    r.request<Leave>();
    EOS_REQUIRE(r.ui.screen == Screen::Title && !r.ui.quit);

    r.ui.screen = Screen::Gameplay; // closing the window asks the same
    requestQuit(r.ui);
    EOS_REQUIRE(r.ui.modal == Modal::ConfirmLeave && !r.ui.quit);
    EOS_REQUIRE(r.click("Leave"));
    r.request<Leave>();
    EOS_REQUIRE(r.ui.quit);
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

void check_turn_start() {
  Rig r(1280, 720);
  r.startGame();
  app::GameSession after;
  EOS_REQUIRE(after.load(r.session.save().blob).accepted);
  reverseStations(after);
  const auto &old = r.session.game().state().stations;
  const auto &now = after.game().state().stations;
  EOS_REQUIRE(old.size() >= 2 && now.size() == old.size());
  EOS_REQUIRE(!(old[0].id == now[0].id));

  r.ui.net.seat = 1;
  for (const auto why : {TurnStartWhy::NextQuarter, TurnStartWhy::CatchingUp}) {
    r.ui.station = 0;
    r.ui.renameStation = 0;
    r.ui.cell = 500;
    r.ui.flight = 99;
    r.ui.partner = 9;
    r.ui.tab = Tab::Commerce;
    r.ui.modal = Modal::None;
    afterTurnStart(r.ui, why, r.session.game(), after.game());
    EOS_REQUIRE(now[r.ui.station].id == old[0].id && now[r.ui.renameStation].id == old[0].id);
    EOS_REQUIRE(r.ui.player == 1 && r.ui.cell < 144 && r.ui.flight == 0 && r.ui.partner < 4);
    EOS_REQUIRE(r.ui.tab == Tab::Commerce);
    EOS_REQUIRE(r.ui.modal == (why == TurnStartWhy::NextQuarter ? Modal::News : Modal::None));
  }
  for (const auto why : {TurnStartWhy::NewGame, TurnStartWhy::Restart}) {
    r.ui.screen = Screen::Lobby;
    afterTurnStart(r.ui, why, r.session.game(), after.game());
    EOS_REQUIRE(r.ui.screen == Screen::Gameplay && r.ui.modal == Modal::Briefing);
    EOS_REQUIRE(r.ui.player == 1 && now[r.ui.station].owner == 1);
    EOS_REQUIRE(r.ui.tab == Tab::Stations);
  }
  // Rejoining: into the game, nothing opens.
  r.ui.screen = Screen::Network;
  afterTurnStart(r.ui, TurnStartWhy::CatchingUp, r.session.game(), after.game());
  EOS_REQUIRE(r.ui.screen == Screen::Gameplay && r.ui.modal == Modal::None);

  // The mission's end shows Standings.
  for (int q = 0; q < 200 && after.game().phase() != game::Phase::kMissionEnd; ++q)
    EOS_REQUIRE(after.apply(nextQuarter()).accepted);
  afterTurnStart(r.ui, TurnStartWhy::NextQuarter, r.session.game(), after.game());
  EOS_REQUIRE(r.ui.tab == Tab::Standings && r.ui.modal == Modal::None);
}

} // namespace

int main() {
  for (const auto &[w, h] : {std::pair<int, int>{1280, 720}, {1024, 640}}) {
    check_network_screen(w, h);
    check_lobby_form(w, h);
    check_lobby(w, h);
    check_top_bar(w, h);
    check_players(w, h);
    check_leave(w, h);
  }
  check_turn_start();
  return 0;
}
