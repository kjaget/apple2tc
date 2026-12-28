#include "UiState.hpp"

#include <algorithm>
#include <random>
#include <utility>

#include "../game/GameConstants.hpp"
#include "../game/queries/News.hpp"
#include "../game/queries/Stations.hpp"

namespace eos::frontend {

namespace {

void enterGameplay(UiState &ui, const game::Game &game, Modal modal) {
  const auto humans = game::queries::topBar(game, 0).humanPlayers;
  ui.screen = Screen::Gameplay;
  // A saved game can be a finished one: its result is on Standings.
  ui.tab = game.phase() == game::Phase::kMissionEnd ? Tab::Standings : Tab::Stations;
  ui.modal = modal;
  ui.player = humans.empty() ? 0 : humans.front();
  ui.station = 0;
  clearStationChoice(ui);
  ui.stationSide = UiState::StationSide::Modules;
  ui.tradeModule.reset();
  ui.tradeTechnology = 0;
  ui.loadModule.reset();
  ui.partner = 0;
  ui.activity = 0;
  ui.focus = UiState::Focus::None;
  ui.flight = 0;
  resetMoneyEntries(ui);
}

// The turn after the end of the mission. The result was shown in place of the news.
void enterPlayedOn(UiState &ui) {
  ui.tab = Tab::Stations;
  ui.modal = Modal::News;
  ui.newsItem = 0;
}

// The station record `index` of `before` in `after`, found by its id.
std::optional<std::size_t>
sameStation(const game::Game &before, const game::Game &after, std::size_t index) {
  const auto &old = before.state().stations;
  if (index >= old.size())
    return std::nullopt;
  const auto &stations = after.state().stations;
  for (std::size_t s = 0; s < stations.size(); ++s)
    if (stations[s].id == old[index].id)
      return s;
  return std::nullopt;
}

// Opens `question`, which remembers what was open. Asked again, quitting wins.
void askToLeave(UiState &ui, Modal question, LeaveTo to) {
  if (ui.leaveAfterSave)
    return;
  if (ui.modal != question) {
    ui.modalBeforeQuit = ui.modal;
    ui.modal = question;
    ui.leaveTo = to;
  } else if (to == LeaveTo::Program) {
    ui.leaveTo = to;
  }
}

// The game is left. The session is the screens' to empty, so the title screen waits for them.
void goWhereAsked(UiState &ui) {
  if (ui.net.phase != NetPhase::Off) {
    leaveNetworkGame(ui);
    return;
  }
  if (ui.leaveTo == LeaveTo::Program)
    ui.quit = true;
  else
    ui.titleDue = true;
  forgetLeave(ui);
}

// Each reason once: a template is many commands, and what stops one of them often stops all.
std::string joinStatus(const std::vector<std::string> &reasons) {
  std::string text;
  for (auto one = reasons.begin(); one != reasons.end(); ++one) {
    const std::string &reason = *one;
    if (std::find(reasons.begin(), one, reason) != one)
      continue;
    if (!text.empty())
      text += "; ";
    text += reason;
  }
  return text;
}

} // namespace

std::string defaultSlotName(std::size_t slot, game::PlayerKind kind) {
  const auto number = std::to_string(slot + 1);
  switch (kind) {
  case game::PlayerKind::kHuman:
    return "Player " + number;
  case game::PlayerKind::kComputer:
    return "Apple " + number;
  case game::PlayerKind::kEmpty:
    break;
  }
  return "New Player";
}

game::SetupGame newSetupForm() {
  game::SetupGame form;
  for (std::size_t s = 0; s < 4; ++s) {
    auto &p = form.players[s];
    p.kind = s == 0 ? game::PlayerKind::kHuman : game::PlayerKind::kEmpty;
    p.name = defaultSlotName(s, p.kind);
    p.color = static_cast<game::PlayerColor>(s);
    p.level = game::ComputerLevel::kAverage; // shown once the slot is a Computer
  }
  // Changed from the original by default (user, 2026-12-22); SetupGame's own default is
  // false, the original's rule.
  form.ownTechnologySpread = true;
  form.rebalanced = true;
  return form;
}

void setMission(game::SetupGame &form, std::size_t mission) {
  form.mission = mission;
  const auto flags = game::missionRuleDefaults(mission);
  form.shuttles = flags.shuttles;
  form.sponsors = flags.sponsors;
  form.ads = flags.ads;
}

void setSlotType(game::SetupGame &form, std::size_t slot, game::PlayerKind kind) {
  auto &p = form.players[slot];
  if (p.name == defaultSlotName(slot, p.kind))
    p.name = defaultSlotName(slot, kind);
  p.kind = kind;
}

std::string sanitizeName(const std::string &name) {
  std::string out;
  for (const char c : name) {
    if (c >= ' ' && c <= '~' && out.size() < game::constants::kPlayerNameLength)
      out.push_back(c);
  }
  return out;
}

bool setupStartable(const game::SetupGame &form) {
  bool human = false;
  for (const auto &p : form.players) {
    if (p.kind == game::PlayerKind::kEmpty)
      continue;
    if (sanitizeName(p.name).empty())
      return false;
    human = human || p.kind == game::PlayerKind::kHuman;
  }
  return human;
}

game::SetupGame setupGameOf(const game::SetupGame &form) {
  game::SetupGame setup = form;
  for (auto &p : setup.players)
    p.name = p.kind == game::PlayerKind::kEmpty ? std::string() : sanitizeName(p.name);
  return setup;
}

std::string sanitizeCode(const std::string &code) {
  std::string out;
  for (char c : code) {
    if (c >= 'a' && c <= 'z')
      c = static_cast<char>(c - 'a' + 'A');
    if (((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) && out.size() < kNetCodeLength)
      out.push_back(c);
  }
  return out;
}

void openLobbyForm(UiState &ui) {
  openNewGame(ui);
  ui.lobbyForm = true;
  ui.setup.players[0].name = sanitizeName(ui.net.name);
}

void openNetwork(UiState &ui) {
  ui.screen = Screen::Network;
  ui.modal = Modal::None;
  ui.lobbyForm = false;
  ui.status.clear();
  ui.netRequests.push_back(Search{true});
}

void confirmLeave(UiState &ui, LeaveTo to) {
  askToLeave(ui, Modal::ConfirmLeave, to);
}

void leaveNetworkGame(UiState &ui) {
  ui.netRequests.push_back(Leave{});
  ui.modal = Modal::None;
  ui.modalBeforeQuit = Modal::None;
  ui.screen = Screen::Title; // also when the program ends: there is no game left to draw
  if (ui.leaveTo == LeaveTo::Program)
    ui.quit = true;
  forgetLeave(ui);
}

void afterTurnStart(
    UiState &ui,
    TurnStartWhy why,
    const game::Game &before,
    const game::Game &after) {
  const std::size_t seat = ui.net.seat < 4 ? ui.net.seat : 0;
  const bool inGame = ui.screen == Screen::Gameplay;
  // Who is choosing a file to save to goes on with that; the News can be opened afterwards.
  const bool choosing = inGame && ui.modal == Modal::FilePrompt && ui.filePrompt.saving;
  const bool fresh = why == TurnStartWhy::NewGame || why == TurnStartWhy::Restart || !inGame;
  const auto owned = game::queries::stations(after, seat);
  std::size_t station = owned.empty() ? 0 : owned.front().index;
  if (fresh) {
    enterGameplay(ui, after, Modal::None);
  } else {
    if (const auto same = sameStation(before, after, ui.station))
      station = *same;
    if (const auto same = sameStation(before, after, ui.renameStation))
      ui.renameStation = *same;
    else
      ui.renameStation = station;
  }
  ui.player = seat;
  ui.station = station;
  ui.useMenuCell.reset();
  ui.stationsBeforeLaunch.reset();
  ui.cell = std::min(ui.cell, UiState::kNoCell);
  if (ui.flight >= after.state().vehicles.size())
    ui.flight = 0;
  if (ui.partner >= 4)
    ui.partner = 0;
  if (ui.activity >= 16)
    ui.activity = 0;
  if (ui.tab == Tab::Shuttles && !shuttlesTabShown(after))
    ui.tab = Tab::Stations;

  if (why == TurnStartWhy::NewGame || why == TurnStartWhy::Restart) {
    ui.modal = Modal::Briefing;
  } else if (why == TurnStartWhy::NextQuarter) {
    const bool ended = after.phase() == game::Phase::kMissionEnd;
    ui.modal = ended ? Modal::None : Modal::News;
    ui.newsItem = 0;
    if (ended)
      ui.tab = Tab::Standings;
  } else if (
      !fresh && before.phase() == game::Phase::kMissionEnd &&
      after.phase() == game::Phase::kPlayerTurn) {
    enterPlayedOn(ui);
  }
  if (choosing)
    ui.modal = Modal::FilePrompt;
}

void setMission(UiState &ui, std::size_t mission) {
  setMission(ui.setup, mission);
}

void clearStationChoice(UiState &ui) {
  ui.cell = UiState::kNoCell;
  ui.module.reset();
  ui.chosenTemplate.clear();
}

void changeTemplates(UiState &ui, TemplateChange change) {
  const auto *rename = std::get_if<RenameTemplate>(&change);
  if (rename != nullptr && ui.chosenTemplate == rename->from &&
      templateNamed(ui.templates, rename->to) == nullptr)
    ui.chosenTemplate = rename->to;
  applyChange(ui.templates, change);
  ui.templateChanges.push_back(std::move(change));
}

void resetMoneyEntries(UiState &ui) {
  ui.deposit = MoneyEntry();
  ui.withdraw = MoneyEntry();
  ui.pay = MoneyEntry();
  ui.borrow = MoneyEntry();
  ui.tradeCash = MoneyEntry();
  ui.price = {};
}

bool shuttlesTabShown(const game::Game &game) {
  return game.ruleFlags().shuttles;
}

bool selectTab(UiState &ui, std::size_t function, const game::Game &game) {
  if (function > 6 || (function == 6 && !shuttlesTabShown(game)))
    return false;
  ui.tab = static_cast<Tab>(function);
  return true;
}

void closeBriefing(UiState &ui, const game::Game &game) {
  ui.modal = game::queries::newsPages(game).empty() ? Modal::None : Modal::News;
  ui.newsItem = 0;
}

bool closeTopModal(UiState &ui, const game::Game &game) {
  if (ui.modal == Modal::None)
    return false;
  if (ui.modal == Modal::ConfirmQuit || ui.modal == Modal::ConfirmLeave) {
    ui.modal = ui.modalBeforeQuit;
    ui.modalBeforeQuit = Modal::None;
    forgetLeave(ui);
    return true;
  }
  if (ui.modal == Modal::FilePrompt) {
    cancelFilePrompt(ui);
    return true;
  }
  if (ui.modal == Modal::Briefing) {
    closeBriefing(ui, game);
    return true;
  }
  ui.modal = Modal::None;
  return true;
}

void requestQuit(UiState &ui) {
  if (ui.screen != Screen::Gameplay) {
    ui.quit = true;
    return;
  }
  askToLeave(
      ui,
      ui.net.phase == NetPhase::Off ? Modal::ConfirmQuit : Modal::ConfirmLeave,
      LeaveTo::Program);
}

void requestMainMenu(UiState &ui) {
  askToLeave(
      ui, ui.net.phase == NetPhase::Off ? Modal::ConfirmQuit : Modal::ConfirmLeave, LeaveTo::Title);
}

void beginSaveAndLeave(UiState &ui) {
  ui.modal = Modal::None;
  ui.modalBeforeQuit = Modal::None;
  ui.leaveAfterSave = true;
}

void leaveWithoutSaving(UiState &ui) {
  ui.modal = Modal::None;
  ui.modalBeforeQuit = Modal::None;
  goWhereAsked(ui);
}

void forgetLeave(UiState &ui) {
  ui.leaveTo = LeaveTo::Title;
  ui.leaveAfterSave = false;
}

void saveDialogDone(UiState &ui, SaveDialog result) {
  if (!ui.leaveAfterSave)
    return;
  if (result == SaveDialog::Saved) {
    goWhereAsked(ui);
    return;
  }
  forgetLeave(ui);
  if (result == SaveDialog::Cancelled)
    ui.status = "Leaving canceled: the game was not saved";
}

void openFilePrompt(
    UiState &ui,
    bool saving,
    std::string folder,
    std::vector<std::string> files,
    std::vector<SavedGame> games) {
  auto &prompt = ui.filePrompt;
  prompt.saving = saving;
  prompt.folder = std::move(folder);
  prompt.files = std::move(files);
  prompt.games = std::move(games);
  if (prompt.name.empty() && saving)
    prompt.name = "game.eos";
  prompt.error.clear();
  prompt.focus = true;
  prompt.chosen.reset();
  ui.modal = Modal::FilePrompt;
}

void cancelFilePrompt(UiState &ui) {
  ui.modal = Modal::None;
  ui.filePrompt.chosen.reset();
  if (ui.filePrompt.saving)
    saveDialogDone(ui, SaveDialog::Cancelled);
}

void afterOutcome(UiState &ui, const app::Outcome &outcome, const game::Game &game) {
  using app::IntentKind;
  if (outcome.kind == IntentKind::kSave || outcome.kind == IntentKind::kLoadRequested)
    return; // save and load wait for the host
  if (!outcome.accepted) {
    ui.status = outcome.reason;
    return;
  }
  ui.status = outcome.reason; // empty, or a note such as a placed module not activated
  switch (outcome.kind) {
  case IntentKind::kSetup:
    enterGameplay(ui, game, Modal::Briefing);
    break;
  case IntentKind::kLoad:
    enterGameplay(ui, game, Modal::None);
    break;
  case IntentKind::kRestart:
    enterGameplay(ui, game, Modal::Briefing);
    break;
  case IntentKind::kPlayOn:
    enterPlayedOn(ui);
    break;
  case IntentKind::kNextQuarter:
    // 69 02 after Next Quarter (kb/notes/news.md 4.1): the news from item 1. A finished
    // mission shows its result on Standings instead.
    ui.modal = game.phase() == game::Phase::kMissionEnd ? Modal::None : Modal::News;
    ui.newsItem = 0;
    if (game.phase() == game::Phase::kMissionEnd)
      ui.tab = Tab::Standings;
    break;
  case IntentKind::kTitle:
    ui.screen = Screen::Title;
    ui.modal = Modal::None;
    break;
  case IntentKind::kQuit:
    ui.quit = true;
    break;
  case IntentKind::kCommand:
  case IntentKind::kSave:
  case IntentKind::kLoadRequested:
    break;
  }
}

void afterOutcomes(UiState &ui, const std::vector<app::Outcome> &outcomes, const game::Game &game) {
  std::vector<std::string> refused;
  for (const auto &outcome : outcomes) {
    afterOutcome(ui, outcome, game);
    if (!outcome.accepted)
      refused.push_back(outcome.reason);
  }
  if (!refused.empty())
    ui.status = joinStatus(refused);
}

std::uint16_t hostSeed() {
  std::random_device device;
  return static_cast<std::uint16_t>(device());
}

void openNewGame(UiState &ui) {
  ui.setup = newSetupForm();
  setMission(ui, 0);
  ui.setup.seed = hostSeed();
  ui.screen = Screen::NewGameSetup;
  ui.lobbyForm = false;
  ui.status.clear();
}

void openOptions(UiState &ui) {
  ui.modal = Modal::Options;
}

} // namespace eos::frontend
