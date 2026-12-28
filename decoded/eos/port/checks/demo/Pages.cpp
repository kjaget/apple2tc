#include "Pages.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <utility>

#include "../../frontend/NetView.hpp"
#include "../../frontend/screens/ActivityFocus.hpp"
#include "../../game/GameConstants.hpp"
#include "../../game/queries/Advanced.hpp"
#include "../../game/queries/Blueprint.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Stations.hpp"
#include "../../game/queries/Texts.hpp"

namespace eos::checks {

namespace {

namespace fe = eos::frontend;
namespace q = eos::game::queries;
using fe::Modal;
using fe::NetPhase;
using fe::NetPresence;
using fe::NetProgress;
using fe::Screen;
using fe::Tab;
using fe::UiState;
using game::Game;
using game::PlayerKind;

using Set = std::function<void(const Game &, UiState &)>;

constexpr std::size_t kOwn = 0; // the player that is shown
const std::string kWidest(game::constants::kPlayerNameLength, 'W');

// ---- states, to be put together

Set tab(Tab shown, Set more = {}) {
  return [=](const Game &game, UiState &ui) {
    ui.tab = shown;
    if (more)
      more(game, ui);
  };
}

Set dialog(Modal modal, Set more = {}) {
  return [=](const Game &game, UiState &ui) {
    ui.modal = modal;
    if (more)
      more(game, ui);
  };
}

// The question that closing the window opens.
Set quitQuestion() {
  return dialog(
      Modal::ConfirmQuit, [](const Game &, UiState &ui) { ui.leaveTo = fe::LeaveTo::Program; });
}

// The n-th station of the player and, when there is one, the module on a cell of it.
Set station(std::size_t n, int cell = -1) {
  return [=](const Game &game, UiState &ui) {
    ui.station = q::stations(game, kOwn).at(n).index;
    if (cell < 0)
      return;
    const auto placed = q::placedModule(game, ui.station, static_cast<std::size_t>(cell));
    ui.cell = placed ? placed->anchor : static_cast<std::size_t>(cell);
    ui.module = placed ? std::optional<std::size_t>(placed->id) : std::nullopt;
  };
}

Set both(Set first, Set second) {
  return [=](const Game &game, UiState &ui) {
    first(game, ui);
    second(game, ui);
  };
}

// The modules of the blueprint that are docked to its Command module by others for which `wanted`
// is true too.
q::Blueprint
docked(const Game &game, q::Blueprint rest, const std::function<bool(std::size_t)> &wanted) {
  std::stable_partition(
      rest.begin(), rest.end(), [](const auto &module) { return module.module == 0; });
  q::Blueprint part;
  for (std::size_t before = rest.size() + 1; rest.size() < before;) {
    before = rest.size();
    rest.erase(
        std::remove_if(
            rest.begin(),
            rest.end(),
            [&](const auto &module) {
              if (!wanted(module.module))
                return false;
              part.push_back(module);
              if (q::checkBlueprint(game, part))
                return true;
              part.pop_back();
              return false;
            }),
        rest.end());
  }
  return part;
}

// What a player may have kept: the stations of a demo game, and of the first one also what can be
// built in the first quarter, and the support modules in its middle alone.
const std::vector<fe::StationTemplate> &keptTemplates() {
  static const auto list = [] {
    const auto year = demoGame(Demo::kYear), first = demoGame(Demo::kFirst);
    std::vector<fe::StationTemplate> made;
    for (const auto &info : q::stations(year.game(), kOwn))
      made.push_back(
          {app::stationLabel(year.game(), info.index), q::blueprintOf(year.game(), info.index)});
    const auto whole = made.front().blueprint;
    const auto available = [&](std::size_t module) {
      return q::moduleAvailable(first.game(), kOwn, module);
    };
    const auto core = [&](std::size_t module) { return module < 9 && available(module); };
    made.insert(
        made.begin(),
        {{"Basic", docked(first.game(), whole, core)},
         {"First year", docked(first.game(), whole, available)}});
    return made;
  }();
  return list;
}

// The templates, on the n-th station of the player; `chosen` is the name of one of them.
Set templates(std::size_t n, std::string chosen = {}) {
  return both(station(n), [=](const Game &, UiState &ui) {
    ui.stationSide = UiState::StationSide::Templates;
    ui.templates = keptTemplates();
    ui.chosenTemplate = ui.templateSought = chosen;
  });
}

// ---- the form of a new game. Of the seats h is a person, c a computer and o nobody.

void fillForm(UiState &ui, std::size_t mission, const std::string &seats, bool wide) {
  ui.setup.seed = 40213;
  fe::setMission(ui, mission);
  for (std::size_t s = 0; s < seats.size(); ++s)
    fe::setSlotType(
        ui.setup,
        s,
        seats[s] == 'h'       ? PlayerKind::kHuman
            : seats[s] == 'c' ? PlayerKind::kComputer
                              : PlayerKind::kEmpty);
  for (auto &player : ui.setup.players)
    player.name = wide ? kWidest : player.name;
}

Set newGame(std::size_t mission, std::string seats, bool wide = false) {
  return [=](const Game &, UiState &ui) {
    fe::openNewGame(ui);
    fillForm(ui, mission, seats, wide);
  };
}

Set lobbyForm(std::size_t mission, std::string seats, bool wide = false) {
  return [=](const Game &, UiState &ui) {
    ui.net.name = "Vega";
    fe::openLobbyForm(ui);
    fillForm(ui, mission, seats, wide);
  };
}

// ---- a network game, as the host layer would tell of it

void fillNet(const Game &game, fe::NetView &net, NetPhase phase, bool host) {
  net.phase = phase;
  net.host = host;
  net.seat = host ? 0 : 1;
  net.name = "Vega";
  net.code = net.joinCode = "K7QM3X";
  net.reach = {
      "On this network: 192.168.1.20, port 24642",
      "From outside: 203.0.113.7, port 24642 (the router must let it in)"};
  const auto &players = game.playerSetups();
  for (std::size_t s = 0; s < net.seats.size() && s < players.size(); ++s) {
    net.seats[s].kind = s < 3 ? PlayerKind::kHuman : PlayerKind::kComputer;
    net.seats[s].name = players[s].name;
    net.seats[s].presence = NetPresence::Here;
  }
  net.lanGames = {
      {"Helios", "192.168.1.31:24642", 5, 2, false},
      {"Red Star", "192.168.1.44:24642", 3, 0, true},
      {"Borealis", "192.168.1.52:24642", 1, 1, false}};
  net.address = net.lanGames.front().address;
}

// Before the game: the Network screen, or the lobby. `change` does the rest.
Set before(NetPhase phase, bool host, std::function<void(fe::NetView &)> change = {}) {
  return [=](const Game &game, UiState &ui) {
    fillNet(game, ui.net, phase, host);
    if (phase == NetPhase::Lobby)
      ui.net.seats[2].presence = NetPresence::Open;
    ui.screen = phase == NetPhase::Lobby ? Screen::Lobby : Screen::Network;
    if (change)
      change(ui.net);
  };
}

// In the game: p plays, e has ended, h was ended by the host, c has a computer for them, a is away;
// x is a computer and - an empty seat. No limit of time when `seconds` is negative.
Set online(bool host, int seconds, std::string seats, Set more = {}) {
  return [=](const Game &game, UiState &ui) {
    fillNet(game, ui.net, NetPhase::Playing, host);
    ui.net.secondsLeft = seconds;
    for (std::size_t s = 0; s < seats.size(); ++s) {
      auto &seat = ui.net.seats[s];
      const char is = seats[s];
      seat.kind = is == '-' ? PlayerKind::kEmpty
          : is == 'x'       ? PlayerKind::kComputer
                            : PlayerKind::kHuman;
      seat.presence = is == 'a' ? NetPresence::Away : NetPresence::Here;
      seat.progress = is == 'e' ? NetProgress::Ended
          : is == 'h'           ? NetProgress::EndedByHost
          : is == 'c'           ? NetProgress::ComputerStands
                                : NetProgress::Playing;
    }
    ui.net.ended = ui.net.seats[ui.net.seat].progress == NetProgress::Ended;
    if (more)
      more(game, ui);
  };
}

void wideNames(fe::NetView &net) {
  net.name = kWidest;
  for (auto &seat : net.seats)
    seat.name = kWidest;
  for (auto &found : net.lanGames)
    found.name = kWidest;
}

// ---- the prompt for a file

// One of each sort: missions with and without an end, of the network, ended, and one that is
// damaged.
void openPrompt(UiState &ui, bool saving, const std::string &name, const std::string &error) {
  using game::PlayerColor;
  const auto saved = [](std::size_t mission,
                        const char *date,
                        unsigned quarter,
                        unsigned limit,
                        const char *written) {
    fe::SavedGame game;
    game.readable = true;
    game.mission = mission;
    game.missionName = q::missionFacts(mission, game::MissionDifficulty::kNormal, true, false).name;
    game.date = date;
    game.quarter = quarter;
    game.limit = limit;
    game.written = written;
    game.players = {
        {"Orbital Dynamics", PlayerColor::kAmber, false},
        {"Helios Corp", PlayerColor::kGreen, true},
        {"Red Star", PlayerColor::kCyan, true}};
    return game;
  };
  std::vector<fe::SavedGame> games = {
      saved(6, "Summer 1997", 6, 40, "26 Dec 2026, 14:05"),
      saved(3, "Summer 1997", 6, 16, "25 Dec 2026, 21:40"),
      saved(3, "Winter 2000", 16, 16, "24 Dec 2026, 9:12"),
      saved(4, "Spring 1996", 1, 0, "23 Dec 2026, 18:33")};
  games[1].network = true;
  games[1].players = {
      {kWidest, PlayerColor::kAmber, false},
      {"Vega", PlayerColor::kGreen, false},
      {"Altair", PlayerColor::kViolet, false},
      {"Deneb", PlayerColor::kCyan, false}};
  games[2].ended = true;
  games.push_back({});
  games.back().written = "10 Dec 2026, 10:00";
  std::vector<std::string> files = {
      "search-life.eos", "mars-with-friends.eos", "mars.eos", "lunar-base.eos", "damaged.eos"};
  for (int more = 1; more <= 5; ++more) { // more than fit
    games.push_back(games[3]);
    files.push_back("lunar-base-" + std::to_string(more) + ".eos");
  }
  fe::openFilePrompt(
      ui, saving, "/home/player/.local/share/eos", std::move(files), std::move(games));
  ui.filePrompt.name = name;
  ui.filePrompt.error = error;
}

Set prompt(bool saving, std::string name, std::string error = {}) {
  return [=](const Game &, UiState &ui) {
    ui.screen = saving ? Screen::Gameplay : Screen::Title;
    openPrompt(ui, saving, name, error);
  };
}

// ---- the list

class Maker {
public:
  std::vector<Page> list;

  void add(std::string name, Set set, Demo game = Demo::kYear, std::vector<Press> presses = {}) {
    list.push_back({std::move(name), game, std::move(set), std::move(presses)});
  }

  void beforeTheGame() {
    const auto title = [](const Game &, UiState &ui) { ui.screen = Screen::Title; };
    add("title", title);
    add("title-options", both(title, dialog(Modal::Options)));
    add("load", prompt(false, ""));
    add("load-failed",
        prompt(false, "damaged.eos", "Load failed: this is not a saved game, or it was damaged."));
    add("new-game", newGame(0, "hooo"));
    add("new-game-goal", newGame(3, "hcoo"));
    add("new-game-four", newGame(6, "hhhh"));
    add("new-game-mixed", newGame(0, "hcco"));
    add("new-game-no-player", newGame(0, "cccc"));
    add("new-game-wide", newGame(5, "hhcc", true));
    add("lobby-form", lobbyForm(0, "hoco"));
    add("lobby-form-four", lobbyForm(4, "hhcc"));
    add("lobby-form-wide", lobbyForm(4, "hhhh", true));
  }

  void network() {
    const auto off = NetPhase::Off, lobby = NetPhase::Lobby;
    add("network", before(off, false));
    add("network-none-found", before(off, false, [](fe::NetView &net) { net.lanGames.clear(); }));
    add("network-many-found", before(off, false, [](fe::NetView &net) {
          for (std::size_t i = 0; i < 6; ++i)
            net.lanGames.push_back(net.lanGames[i]);
        }));
    add("network-other-versions", before(off, false, [](fe::NetView &net) {
          net.lanGames[0].update = fe::NetLanGame::Update::Ours;
          net.lanGames[1].update = fe::NetLanGame::Update::Theirs;
          net.lanGames[2].running = true;
        }));
    add("network-no-name", before(off, false, [](fe::NetView &net) { net.name.clear(); }));
    add("network-no-code", before(off, false, [](fe::NetView &net) { net.joinCode.clear(); }));
    add("network-connecting",
        before(off, false, [](fe::NetView &net) { net.phase = NetPhase::Connecting; }));
    add("network-refused", before(off, false, [](fe::NetView &net) {
          net.message = "The code is wrong or the game is full";
          net.canRejoin = true;
        }));
    add("network-wide", before(off, false, wideNames));
    add("network-relay", before(off, false, [](fe::NetView &net) {
          net.viaRelay = net.joinRelay = true;
          net.relay = "relay.example.org";
          net.relayKey = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
        }));
    add("lobby", before(lobby, true));
    add("lobby-full", before(lobby, true, [](fe::NetView &net) {
          for (auto &seat : net.seats)
            seat = {PlayerKind::kHuman, seat.name, NetPresence::Here, NetProgress::Playing};
        }));
    add("lobby-two-computers", before(lobby, true, [](fe::NetView &net) {
          net.seats[1].kind = net.seats[2].kind = PlayerKind::kComputer;
          net.seats[3].kind = PlayerKind::kEmpty;
        }));
    add("lobby-saved", before(lobby, true, [](fe::NetView &net) { net.saved = true; }));
    add("lobby-guest", before(lobby, false));
    add("lobby-wide", before(lobby, true, wideNames));
    add("lobby-relay", before(lobby, true, [](fe::NetView &net) {
          net.reach.push_back("Relay relay.example.org: open");
        }));
    add("online", online(true, 272, "peex"));
    add("online-ended", online(false, 20, "peex"));
    add("online-players", online(true, 272, "peex", dialog(Modal::Players)));
    add("online-players-guest", online(false, 30, "pehc", dialog(Modal::Players)));
    add("online-players-away", online(true, -1, "paex", dialog(Modal::Players)));
    add("online-players-ended", online(true, -1, "epex", dialog(Modal::Players)));
    add("online-players-wide", online(true, 272, "pppp", [](const Game &, UiState &ui) {
          wideNames(ui.net);
          ui.modal = Modal::Players;
        }));
    add("online-leave", online(true, 272, "peex", dialog(Modal::ConfirmLeave)));
    add("online-leave-guest", online(false, -1, "ppex", dialog(Modal::ConfirmLeave)));
    add("online-quarter", online(true, 272, "peex", dialog(Modal::ConfirmQuarter)));
    add("online-quit", online(false, -1, "ppex", quitQuestion()));
  }

  void stations() {
    add("stations", station(0));
    add("stations-chosen", station(0, 62));
    add("stations-luna", station(1));
    add("stations-mars", station(2));
    add("stations-listener", station(3));
    add("stations-use-menu", station(0), Demo::kYear, {{"cell:52", true}});
    add("stations-rename", station(0), Demo::kYear, {{"Freedom  Class 2###station:0", true}});
    add("stations-first", station(0), Demo::kFirst);
    add("stations-full", station(0), Demo::kFull);
    add("stations-wide", station(0), Demo::kWide);
    add("stations-who-plays", station(0), Demo::kWide, {{"##playerchip"}});
    add("station-type", dialog(Modal::StationType));
    const auto launch = [](std::uint8_t code, std::size_t planet, std::size_t body) {
      return dialog(Modal::NewStation, [=](const Game &, UiState &ui) {
        ui.newStationClass = code;
        ui.newStationPlanet = planet;
        ui.newStationBody = body;
      });
    };
    add("new-station", launch(0, 2, 0));
    add("new-station-moon-base", launch(20, 2, 3));
    add("new-station-settlement", launch(10, 4, 3));
    add("new-station-colony", launch(14, 2, 1));
  }

  void stationTemplates() {
    const auto pressed = [](const std::string &key) {
      return std::vector<Press>{{key + "##template"}};
    };
    add("templates", templates(0), Demo::kFirst);
    add("templates-none",
        both(templates(0), [](const Game &, UiState &ui) { ui.templates.clear(); }),
        Demo::kFirst);
    add("templates-chosen", templates(0, "Basic"), Demo::kFirst);
    add("templates-too-dear", templates(0, "First year"), Demo::kFirst);
    add("templates-locked", templates(0, "Listener"), Demo::kFirst);
    add("templates-in-the-way", templates(0, "Luna Gate"), Demo::kFull);
    add("templates-here", templates(0, "Freedom"), Demo::kFull);
    add("templates-shuttles", templates(14, "Freedom"), Demo::kCargo);
    add("templates-save", templates(0), Demo::kYear, pressed("Save This Station"));
    add("templates-rename", templates(0, "Basic"), Demo::kYear, pressed("Rename"));
    add("templates-delete", templates(0, "Basic"), Demo::kYear, pressed("Delete"));
    add("templates-wide",
        both(
            templates(0, kWidest),
            [](const Game &, UiState &ui) {
              for (int i = 0; ui.templates.size() < fe::kTemplates; ++i)
                ui.templates.push_back(ui.templates[static_cast<std::size_t>(i)]);
              for (std::size_t i = 0; i < ui.templates.size(); ++i)
                ui.templates[i].name = i == 20 ? kWidest : std::string(16, 'W') + std::to_string(i);
            }),
        Demo::kWide);
  }

  // The stations that are built from cargo, and those that travel.
  void cargo() {
    constexpr const char *kNames[] = {
        "modules",
        "on-its-way",
        "cargoliner",
        nullptr,
        "hospital",
        "slipway",
        nullptr,
        "moon-base",
        nullptr,
        "smelter",
        nullptr,
        "colony",
        "explorer",
        "nothing-yet",
        "free-form"};
    for (std::size_t n = 0; n < std::size(kNames); ++n) {
      if (kNames[n] != nullptr)
        add("cargo-" + std::string(kNames[n]), station(n), Demo::kCargo);
    }
    add("cargo-type", both(station(0), dialog(Modal::StationType)), Demo::kCargo);
    add("flight-under-way", both(station(1), dialog(Modal::Flight)), Demo::kCargo);
    add("flight", both(station(2), dialog(Modal::Flight)), Demo::kCargo);
    add("flight-far",
        both(
            station(2),
            dialog(
                Modal::Flight,
                [](const Game &, UiState &ui) {
                  ui.cargoPlanet = 4;
                  ui.cargoBody = 3;
                })),
        Demo::kCargo);
    // As the key does it: with the type and the place that the station has.
    const auto change = [](const Game &game, UiState &ui) {
      const auto info = q::classInfo(game, ui.station);
      ui.newStationClass = info ? info->classCode : std::uint8_t{0};
      ui.newStationPlanet = info ? info->location.planet : 2;
      ui.newStationBody = info ? info->location.body : 0;
    };
    add("change-station", both(station(13), dialog(Modal::ChangeStation, change)), Demo::kCargo);
    add("change-station-free-form",
        both(station(14), dialog(Modal::ChangeStation, change)),
        Demo::kCargo);
  }

  void money() {
    const auto gives = [](std::size_t kind) {
      return tab(Tab::Balance, [=](const Game &, UiState &ui) { ui.tradeKind = kind; });
    };
    add("balance", tab(Tab::Balance));
    add("balance-give-module", gives(1));
    add("balance-give-technology", gives(2));
    add("balance-amounts", tab(Tab::Balance, [](const Game &, UiState &ui) {
          ui.deposit.preset(model::Megacredits::from_ticks_unchecked(1000));
          ui.tradeCash.preset(model::Megacredits::from_ticks_unchecked(500));
        }));
    add("balance-bad-amount",
        tab(Tab::Balance, [](const Game &, UiState &ui) { ui.deposit.type("12.55"); }));
    add("balance-gifts", tab(Tab::Balance), Demo::kGifts);
    add("balance-gifts-technology", gives(2), Demo::kGifts);
    add("balance-first", tab(Tab::Balance), Demo::kFirst);
    add("balance-original", tab(Tab::Balance), Demo::kOriginal);
    add("balance-loss", tab(Tab::Balance), Demo::kLoss);
    add("balance-rich", tab(Tab::Balance), Demo::kRich);
    add("balance-full", tab(Tab::Balance), Demo::kFull);
    add("balance-wide", tab(Tab::Balance), Demo::kWide);
    const auto activity = [](const Game &, UiState &ui) { fe::clickActivity(ui, 3); };
    add("commerce", tab(Tab::Commerce));
    add("commerce-activity", tab(Tab::Commerce, activity));
    add("commerce-module",
        tab(Tab::Commerce, [](const Game &, UiState &ui) { fe::clickModule(ui, 15); }));
    add("commerce-bad-price",
        tab(Tab::Commerce, [](const Game &, UiState &ui) { ui.price[0].type("1.55"); }));
    add("commerce-first", tab(Tab::Commerce), Demo::kFirst);
    add("commerce-original", tab(Tab::Commerce), Demo::kOriginal);
    add("commerce-loss", tab(Tab::Commerce), Demo::kLoss);
    add("commerce-rich", tab(Tab::Commerce), Demo::kRich);
    add("commerce-full", tab(Tab::Commerce), Demo::kFull);
    add("commerce-full-activity", tab(Tab::Commerce, activity), Demo::kFull);
    add("research", tab(Tab::Research));
    add("research-activity",
        tab(Tab::Research, [](const Game &, UiState &ui) { fe::clickActivity(ui, 2); }));
    add("research-module",
        tab(Tab::Research, [](const Game &, UiState &ui) { fe::clickModule(ui, 9); }));
    add("research-first", tab(Tab::Research), Demo::kFirst);
    add("research-original", tab(Tab::Research), Demo::kOriginal);
    add("research-full", tab(Tab::Research), Demo::kFull);
  }

  void space() {
    const auto probes = [](std::size_t planet, std::size_t body) {
      return tab(Tab::Probes, [=](const Game &, UiState &ui) {
        ui.probePlanet = planet;
        ui.probeBody = body;
      });
    };
    add("probes", probes(0, 0));
    add("probes-jupiter", probes(4, 3));
    add("probes-first", probes(8, 0), Demo::kFirst);
    add("shuttles", tab(Tab::Shuttles));
    add("shuttles-to-load", tab(Tab::Shuttles, [](const Game &, UiState &ui) {
          ui.flight = 2;
          ui.loadModule = 2;
        }));
    add("shuttles-original", tab(Tab::Shuttles), Demo::kOriginal);
  }

  void standings() {
    add("standings", tab(Tab::Standings));
    add("standings-goal", tab(Tab::Standings), Demo::kRace);
    add("standings-won", tab(Tab::Standings), Demo::kWon);
    add("standings-lost", tab(Tab::Standings), Demo::kLost);
    add("standings-wide", tab(Tab::Standings), Demo::kWide);
    add("standings-full", tab(Tab::Standings), Demo::kFull);
  }

  void questions() {
    add("options", dialog(Modal::Options));
    add("briefing", dialog(Modal::Briefing));
    add("briefing-goal", dialog(Modal::Briefing), Demo::kRace);
    add("quarter", dialog(Modal::ConfirmQuarter));
    add("quit", quitQuestion());
    add("leave", dialog(Modal::ConfirmQuit));
    add("save", prompt(true, "search-life"));
    add("save-new", prompt(true, "probes"));
  }

  void news() {
    constexpr std::size_t kSorts = 20; // Demo::kNews has as many
    for (std::size_t item = 0; item < kSorts; ++item)
      add("news-" + std::to_string(item + 1),
          dialog(Modal::News, [=](const Game &, UiState &ui) { ui.newsItem = item; }),
          Demo::kNews);
  }

  void encyclopedia() {
    const auto entry = [](std::size_t topic, std::size_t number, std::size_t place = 0) {
      return dialog(Modal::Encyclopedia, [=](const Game &, UiState &ui) {
        ui.encyclopediaTopic = topic;
        ui.encyclopediaEntry = number;
        ui.encyclopediaPlace = place;
      });
    };
    constexpr std::pair<std::size_t, std::size_t> kEntries[] = {
        {0, 0}, {0, 8}, {1, 0}, {1, 14}, {1, 17}, {2, 0}, {2, 20}, {3, 0}, {3, 9}, {4, 0}, {4, 5}};
    for (const auto &[topic, number] : kEntries)
      add("encyclopedia-" + std::to_string(topic + 1) + "-" + std::to_string(number + 1),
          entry(topic, number));
    add("encyclopedia-place", entry(0, 4, 3));
    add("encyclopedia-search", dialog(Modal::Encyclopedia, [](const Game &, UiState &ui) {
          ui.encyclopediaSearch = "ore";
        }));
  }
};

std::vector<Page> makePages() {
  Maker make;
  make.beforeTheGame();
  make.network();
  make.stations();
  make.stationTemplates();
  make.cargo();
  make.money();
  make.space();
  make.standings();
  make.questions();
  make.news();
  make.encyclopedia();
  return std::move(make.list);
}

} // namespace

const std::vector<Page> &pages() {
  static const std::vector<Page> list = makePages();
  return list;
}

fe::UiState stateOf(const Page &page, const Game &game) {
  fe::UiState ui;
  ui.screen = Screen::Gameplay;
  station(0)(game, ui);
  if (page.set)
    page.set(game, ui);
  return ui;
}

} // namespace eos::checks
