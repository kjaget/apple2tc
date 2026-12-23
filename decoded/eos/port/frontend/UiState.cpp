#include "UiState.hpp"

#include <random>
#include <utility>

#include "../game/GameConstants.hpp"
#include "../game/queries/News.hpp"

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
  ui.cell = 0;
  ui.module.reset();
  ui.tradeModule.reset();
  ui.tradeTechnology = 0;
  ui.loadModule.reset();
  ui.deliverModule.reset();
  ui.partner = 0;
  resetMoneyEntries(ui);
}

std::string joinStatus(const std::vector<std::string> &reasons) {
  std::string text;
  for (const auto &reason : reasons) {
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

void setMission(UiState &ui, std::size_t mission) {
  setMission(ui.setup, mission);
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
  if (ui.modal == Modal::ConfirmQuit) {
    ui.modal = ui.modalBeforeQuit;
    ui.modalBeforeQuit = Modal::None;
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
  if (ui.quitAfterSave || ui.modal == Modal::ConfirmQuit)
    return;
  ui.modalBeforeQuit = ui.modal;
  ui.modal = Modal::ConfirmQuit;
}

void beginSaveAndQuit(UiState &ui) {
  ui.modal = Modal::None;
  ui.modalBeforeQuit = Modal::None;
  ui.quitAfterSave = true;
}

void quitWithoutSaving(UiState &ui) {
  ui.modal = Modal::None;
  ui.modalBeforeQuit = Modal::None;
  ui.quit = true;
}

void saveDialogDone(UiState &ui, SaveDialog result) {
  if (!ui.quitAfterSave)
    return;
  ui.quitAfterSave = false;
  if (result == SaveDialog::Saved)
    ui.quit = true;
  else if (result == SaveDialog::Cancelled)
    ui.status = "Quit cancelled: the game was not saved";
}

void openFilePrompt(UiState &ui, bool saving, std::string folder, std::vector<std::string> files) {
  auto &prompt = ui.filePrompt;
  prompt.saving = saving;
  prompt.folder = std::move(folder);
  prompt.files = std::move(files);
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
  ui.status.clear();
}

void openOptions(UiState &ui) {
  ui.modal = Modal::Options;
}

} // namespace eos::frontend
