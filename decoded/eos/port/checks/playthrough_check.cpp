#include <algorithm>
#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "../game/Controller.hpp"
#include "../ports/Clock.hpp"
#include "../ports/SaveStorage.hpp"
#include "../ui/GamePresenter.hpp"
#include "../ui/StartupPresenter.hpp"

namespace {

struct Row {
  std::string test_case;
  std::size_t step{};
  std::string input;
  std::string screen;
  std::string phase;
  std::string change;
};

std::vector<std::string> split(const std::string& line) {
  std::vector<std::string> fields;
  std::istringstream input(line);
  std::string field;
  while (std::getline(input, field, '\t')) fields.push_back(field);
  return fields;
}

bool readRows(const std::filesystem::path& path, std::vector<Row>& rows) {
  std::ifstream input(path);
  std::string line;
  if (!input || !std::getline(input, line) ||
      line != "case\tstep\tinput\texpected_screen\texpected_phase\tstate_change") {
    return false;
  }
  while (std::getline(input, line)) {
    const auto fields = split(line);
    if (fields.size() != 6) return false;
    std::size_t step = 0;
    try {
      step = static_cast<std::size_t>(std::stoul(fields[1]));
    } catch (...) {
      return false;
    }
    rows.push_back({fields[0], step, fields[2], fields[3], fields[4],
                    fields[5]});
  }
  return input.eof();
}

const char* phaseName(eos::game::Phase phase) {
  using eos::game::Phase;
  switch (phase) {
    case Phase::kTitle: return "kTitle";
    case Phase::kMissionChoice: return "kMissionChoice";
    case Phase::kPlayerSetup: return "kPlayerSetup";
    case Phase::kPlayerTurn: return "kPlayerTurn";
    case Phase::kComputerTurn: return "kComputerTurn";
    case Phase::kSettlement: return "kSettlement";
    case Phase::kMissionEnd: return "kMissionEnd";
  }
  return "unknown";
}

const char* screenName(eos::ui::ScreenId screen) {
  using eos::ui::ScreenId;
  switch (screen) {
    case ScreenId::kBoot: return "Boot";
    case ScreenId::kOpening: return "Opening";
    case ScreenId::kDisplayMode: return "DisplayQuestion";
    case ScreenId::kTitleMenu: return "TitleMenu";
    case ScreenId::kMissionChoice: return "MissionChoice";
    case ScreenId::kMissionLoading: return "MissionLoading";
    case ScreenId::kMissionProfile: return "MissionProfile";
    case ScreenId::kPlayerSetup: return "PlayerSetup";
    case ScreenId::kPlayerType: return "PlayerType";
    case ScreenId::kPlayerTurn: return "Players/Main";
    case ScreenId::kSettlement: return "Settlement";
    case ScreenId::kNews: return "News";
    case ScreenId::kMissionEnd: return "MissionEnd";
    case ScreenId::kBlocked: return "Blocked";
  }
  return "unknown";
}

bool readAction(std::istringstream& fields, eos::game::LegalAction& action) {
  using namespace eos::game;
  std::string name;
  unsigned value = 0;
  unsigned flag = 0;
  if (!(fields >> name >> action.player)) return false;
  if (name == "place") {
    action.kind = LegalActionKind::kPlaceModule;
    if (!(fields >> action.subject >> action.module >> action.row >>
          action.column >> value >> flag) || value > 3 || flag > 1) return false;
    action.rotation = static_cast<construction::Rotation>(value);
    action.flag = flag != 0;
  } else if (name == "use") {
    action.kind = LegalActionKind::kChangeModuleUse;
    std::string use;
    if (!(fields >> action.subject >> action.target >> use >> flag) || flag > 1)
      return false;
    if (use == "inactive") action.use = construction::UseState::kInactive;
    else if (use == "commerce") action.use = construction::UseState::kCommerce;
    else if (use == "research") action.use = construction::UseState::kResearch;
    else return false;
    action.flag = flag != 0;
  } else if (name == "bank") {
    action.kind = LegalActionKind::kBank;
    std::string operation;
    if (!(fields >> operation >> action.amount_ticks)) return false;
    if (operation == "deposit")
      action.bank_operation = finance::BankOperation::kDeposit;
    else if (operation == "withdraw")
      action.bank_operation = finance::BankOperation::kWithdraw;
    else if (operation == "pay-loan")
      action.bank_operation = finance::BankOperation::kPayLoan;
    else if (operation == "make-loan")
      action.bank_operation = finance::BankOperation::kMakeLoan;
    else return false;
  } else if (name == "trade") {
    action.kind = LegalActionKind::kTradeCash;
    if (!(fields >> action.subject >> action.amount_ticks)) return false;
  } else if (name == "probe") {
    action.kind = LegalActionKind::kLaunchProbe;
    if (!(fields >> action.subject >> action.target >> value) || value > 255)
      return false;
    action.option = static_cast<std::uint8_t>(value);
  } else if (name == "mission") {
    action.kind = LegalActionKind::kLoadMission;
    if (!(fields >> action.subject >> action.module)) return false;
  } else if (name == "charge") {
    action.kind = LegalActionKind::kSetCharge;
    if (!(fields >> action.subject >> action.amount_ticks >> flag) || flag > 1)
      return false;
    action.flag = flag != 0;
  } else if (name == "research") {
    action.kind = LegalActionKind::kSetResearchGoal;
    if (!(fields >> action.subject >> value) || value > 255) return false;
    action.option = static_cast<std::uint8_t>(value);
  } else {
    return false;
  }
  fields >> std::ws;
  return fields.eof();
}

bool runFlow(const std::filesystem::path& path, eos::game::Controller& controller,
             const std::string& expected) {
  std::ifstream input(path);
  std::string line;
  bool started = false;
  bool found = false;
  while (std::getline(input, line)) {
    std::istringstream fields(line);
    std::string command;
    fields >> command;
    if (command == "new") {
      eos::game::NewGame request;
      if (started || !(fields >> request.mission >> request.rng_seed)) return false;
      request.players = std::array<eos::game::PlayerSetup, 4>{{
          {"A", eos::game::PlayerKind::kHuman},
          {"B", eos::game::PlayerKind::kComputer},
          {"C", eos::game::PlayerKind::kHuman},
          {"D", eos::game::PlayerKind::kComputer}}};
      if (!controller.newGame(request)) return false;
      started = true;
    } else if (command == "action") {
      eos::game::LegalAction action;
      if (!started || !readAction(fields, action)) return false;
      const auto before = controller.save();
      if (!before || !controller.process(action)) return false;
      const auto after = controller.save();
      if (!after || after.blob == before.blob) return false;
      if (expected == "place" || expected == "use") {
        eos::state::GameState oldState;
        if (!eos::state::load(oldState, before.blob) ||
            oldState.stations[0].metadata ==
                controller.game().state().stations[0].metadata) return false;
      } else if (expected == "bank" || expected == "trade") {
        eos::state::GameState oldState;
        if (!eos::state::load(oldState, before.blob) ||
            oldState.players[0].cash ==
                controller.game().state().players[0].cash) return false;
      } else if (expected == "probe") {
        eos::state::GameState oldState;
        if (!eos::state::load(oldState, before.blob) ||
            oldState.probes.size() == controller.game().state().probes.size())
          return false;
      }
      found = found || line.find(" " + expected + " ") != std::string::npos;
    } else if (command == "next") {
      if (!started || !controller.process(eos::game::NextQuarter{})) return false;
    } else {
      return false;
    }
  }
  return input.eof() && started && found &&
         controller.game().phase() == eos::game::Phase::kPlayerTurn;
}

struct Session {
  eos::game::Controller controller;
  eos::ui::StartupPresenter startup{controller};
  std::unique_ptr<eos::ui::GamePresenter> gameplay;
  eos::ports::MemorySaveStorage storage;
  eos::state::Blob saved;
  bool opening_complete{};

  void openMain() {
    gameplay = std::make_unique<eos::ui::GamePresenter>(controller);
    gameplay->afterSetup();
  }
};

bool execute(const Row& row, Session& session, const std::filesystem::path& flows,
             std::string& screen, eos::game::Phase& oldPhase,
             std::string& detail) {
  using namespace eos;
  oldPhase = session.controller.game().phase();
  const auto separator = row.input.find(':');
  const auto command = row.input.substr(0, separator);
  const auto argument = separator == std::string::npos
                            ? std::string{}
                            : row.input.substr(separator + 1);
  if (command == "C" || command == "B") {
    ports::ImmediateClock clock;
    session.startup.runOpening(clock);
    const auto result = session.startup.input(ports::KeyEvent{
        ports::Key::kCharacter, static_cast<std::uint8_t>(command[0])});
    if (result.empty() || session.startup.displayMode() ==
                              ui::DisplayMode::kUnselected) return false;
    screen = screenName(session.startup.view().screen);
  } else if (command == "NEW") {
    const auto result = session.startup.input(
        ports::KeyEvent{ports::Key::kReturn, 0});
    if (result.empty() || session.controller.game().phase() !=
                              game::Phase::kMissionChoice) return false;
    screen = screenName(session.startup.view().screen);
  } else if (command == "MISSION") {
    const auto mission = static_cast<std::size_t>(std::stoul(argument));
    for (std::size_t i = 0; i < mission; ++i)
      (void)session.startup.input(
          ports::KeyEvent{ports::Key::kDown, 0});
    const auto result = session.startup.input(
        ports::KeyEvent{ports::Key::kReturn, 0});
    if (result.empty() || session.controller.game().mission() != mission)
      return false;
    session.startup.present();
    session.startup.tick(0);
    screen = screenName(session.startup.view().screen);
  } else if (command == "PLAYER") {
    const auto split_at = argument.find(':');
    if (split_at == std::string::npos) return false;
    const auto player = static_cast<std::size_t>(
        std::stoul(argument.substr(0, split_at)));
    const auto kind = argument.substr(split_at + 1);
    if (player >= 4 || (kind != "human" && kind != "computer")) return false;
    for (std::size_t i = 0; i < player; ++i)
      (void)session.startup.input(
          ports::KeyEvent{ports::Key::kDown, 0});
    (void)session.startup.input(
        ports::KeyEvent{ports::Key::kReturn, 0});
    if (kind == "computer")
      (void)session.startup.input(
          ports::KeyEvent{ports::Key::kDown, 0});
    const auto result = session.startup.input(
        ports::KeyEvent{ports::Key::kReturn, 0});
    if (result.empty()) return false;
    const auto& setup = session.controller.game().playerSetups()[player];
    if (setup.kind != (kind == "human" ? game::PlayerKind::kHuman
                                         : game::PlayerKind::kComputer))
      return false;
    if (session.controller.game().phase() == game::Phase::kPlayerTurn) {
      session.startup.present();
      session.startup.tick(0);
      session.startup.present();
      session.startup.tick(80);
      session.openMain();
      screen = "Players/Main";
    } else {
      screen = screenName(session.startup.view().screen);
    }
  } else if (command == "ACTION") {
    if (row.test_case.rfind("flow-", 0) != 0) return false;
    const auto path = flows / (row.test_case.substr(5) + ".pkeys");
    if (!runFlow(path, session.controller, argument)) {
      detail = "blocked flow/action: " + path.filename().string();
      return false;
    }
    game::Controller repeated;
    if (!runFlow(path, repeated, argument) ||
        repeated.save().blob != session.controller.save().blob) {
      detail = "non-deterministic checkpoint: " + path.filename().string();
      return false;
    }
    session.openMain();
    screen = session.gameplay->view().title;
    if (screen == "Players") screen = "Players/Main";
  } else if (command == "SAVE") {
    const auto saved = session.controller.save();
    if (!saved || !session.storage.write(saved.blob).ok) return false;
    session.saved = saved.blob;
    screen = "Players/Main";
  } else if (command == "RESTART") {
    if (!session.controller.restart() ||
        session.controller.save().blob != session.saved) return false;
    session.openMain();
    screen = "Players/Main";
  } else if (command == "NEXT") {
    if (!session.gameplay) session.openMain();
    if (session.gameplay->screen() == ui::GameplayScreen::kPlayers) {
      const auto count = session.gameplay->view().selectableItems.size();
      if (!count || !session.gameplay->select(count - 1)) return false;
    } else {
      if (!session.controller.process(game::NextQuarter{})) return false;
      session.gameplay->open(
          session.controller.game().phase() == game::Phase::kMissionEnd
              ? ui::GameplayScreen::kMissionEnd
              : ui::GameplayScreen::kNews);
    }
    screen = session.gameplay->view().title;
    if (session.gameplay->screen() == ui::GameplayScreen::kMissionEnd)
      screen = "MissionEnd";
  } else {
    return false;
  }
  return true;
}

bool validChange(const Row& row, const eos::game::Game& game,
                 eos::game::Phase before, const eos::state::Blob& oldBlob,
                 std::uint8_t oldQuarter,
                 const std::array<eos::game::PlayerSetup, 4>& oldPlayers,
                 const Session& session) {
  if (row.change == "none") return true;
  if (row.change == "phase") return game.phase() != before;
  if (row.change == "setup") {
    for (std::size_t i = 0; i < oldPlayers.size(); ++i) {
      if (game.playerSetups()[i].name != oldPlayers[i].name ||
          game.playerSetups()[i].kind != oldPlayers[i].kind ||
          game.playerSetups()[i].color != oldPlayers[i].color) return true;
    }
    return false;
  }
  const auto now = game.checkpoint();
  if (!now) return false;
  if (oldBlob.empty()) return !now.blob.empty();
  if (row.change == "money") {
    eos::state::GameState oldState;
    return eos::state::load(oldState, oldBlob) &&
           oldState.players[0].cash != game.state().players[0].cash;
  }
  if (row.change == "station") {
    eos::state::GameState oldState;
    return eos::state::load(oldState, oldBlob) &&
           oldState.stations[0].metadata != game.state().stations[0].metadata;
  }
  if (row.change == "probe") {
    eos::state::GameState oldState;
    if (!eos::state::load(oldState, oldBlob)) return false;
    const auto& beforeProbes = oldState.probes;
    const auto& afterProbes = game.state().probes;
    return beforeProbes.size() != afterProbes.size() ||
           (!afterProbes.empty() &&
            beforeProbes.back().opaque != afterProbes.back().opaque);
  }
  if (row.change == "quarter") return game.state().quarter > oldQuarter;
  if (row.change == "save") return !session.saved.empty();
  if (row.change == "restart") return now.blob == session.saved;
  if (row.change == "mission-end")
    return game.phase() == eos::game::Phase::kMissionEnd;
  return false;
}

}  // namespace

int main(int argc, char** argv) {
  const auto here = std::filesystem::path(__FILE__).parent_path();
  const auto tsv = argc > 1 ? std::filesystem::path(argv[1])
                            : here / "playthrough.tsv";
  const auto flows = argc > 2 ? std::filesystem::path(argv[2])
                              : here / "flows";
  std::vector<Row> rows;
  if (!readRows(tsv, rows) || rows.empty()) {
    std::cerr << "invalid playthrough TSV\n";
    return 1;
  }

  std::set<std::string> display_modes;
  std::set<std::size_t> mission_choices;
  std::set<std::size_t> player_choices;
  std::set<std::string> player_kinds;
  std::size_t missions = 0;
  std::size_t players = 0;
  std::size_t actions = 0;
  std::size_t saves = 0;
  std::size_t restarts = 0;
  std::size_t ends = 0;
  std::string previous_case;
  std::size_t previous_step = 0;
  std::unique_ptr<Session> session;
  for (const auto& row : rows) {
    if (row.test_case != previous_case) {
      if (!previous_case.empty() && row.test_case < previous_case) {
        std::cerr << "playthrough cases are not sorted\n";
        return 1;
      }
      previous_case = row.test_case;
      previous_step = 0;
      session = std::make_unique<Session>();
    }
    if (row.step <= previous_step) {
      std::cerr << "steps are not numerically increasing in " << row.test_case
                << '\n';
      return 1;
    }
    previous_step = row.step;
    const auto oldBlobResult = session->controller.save();
    const auto oldBlob =
        oldBlobResult ? oldBlobResult.blob : eos::state::Blob{};
    const auto oldQuarter = session->controller.game().state().quarter;
    const auto oldPlayers = session->controller.game().playerSetups();
    auto oldPhase = eos::game::Phase::kTitle;
    std::string screen;
    std::string detail;
    if (!execute(row, *session, flows, screen, oldPhase, detail)) {
      std::cerr << (detail.empty() ? "blocked playthrough row" : detail)
                << ": " << row.test_case << ':' << row.step << '\n';
      return 1;
    }
    const auto phase = phaseName(session->controller.game().phase());
    if (screen != row.screen ||
        (row.phase != "-" && phase != row.phase) ||
        !validChange(row, session->controller.game(), oldPhase, oldBlob,
                     oldQuarter, oldPlayers,
                     *session)) {
      std::cerr << "playthrough mismatch " << row.test_case << ':' << row.step
                << " screen=" << screen << " phase=" << phase
                << " change=" << row.change << '\n';
      return 1;
    }
    if (row.input == "C" || row.input == "B")
      display_modes.insert(row.input);
    if (row.input.rfind("MISSION:", 0) == 0) {
      ++missions;
      mission_choices.insert(static_cast<std::size_t>(
          std::stoul(row.input.substr(8))));
    }
    if (row.input.rfind("PLAYER:", 0) == 0) {
      ++players;
      const auto colon = row.input.find(':', 7);
      if (colon != std::string::npos) {
        player_choices.insert(static_cast<std::size_t>(
            std::stoul(row.input.substr(7, colon - 7))));
        player_kinds.insert(row.input.substr(colon + 1));
      }
    }
    if (row.input.rfind("ACTION:", 0) == 0) ++actions;
    if (row.input == "SAVE") ++saves;
    if (row.input == "RESTART") ++restarts;
    if (row.change == "mission-end") ++ends;
  }

  const std::vector<std::string> expected_actions{
      "place", "use", "bank", "probe", "mission", "charge", "research",
      "trade"};
  bool action_coverage = true;
  for (const auto& name : expected_actions) {
    action_coverage = action_coverage &&
        std::any_of(rows.begin(), rows.end(), [&](const Row& row) {
          return row.input == "ACTION:" + name;
        });
  }
  const auto gameplay_routes = eos::ui::GamePresenter::routeCount();
  if (display_modes.size() < 2 || mission_choices.size() < 2 ||
      player_choices.size() < 4 || player_kinds.size() < 2 ||
      actions < expected_actions.size() || !action_coverage || saves < 1 ||
      restarts < 1 || ends < 1) {
    std::cerr << "playthrough coverage shortfall: modes=" << display_modes.size()
              << " missions=" << mission_choices.size() << " players="
              << player_choices.size()
              << " actions=" << actions << " save/restart=" << saves << '/'
              << restarts << " mission-end=" << ends << '\n';
    return 1;
  }
  std::cout << "playthrough passed: " << display_modes.size()
            << " display modes, " << mission_choices.size() << " missions, "
            << player_choices.size() << " players, "
            << actions << " action flows, save/restart and mission end; "
            << eos::ui::startupRoutes().size() << " startup routes, "
            << gameplay_routes.routes << '/' << gameplay_routes.screens
            << " gameplay routes/screens\n";
}
