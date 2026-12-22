#include "UiState.hpp"

#include <random>

namespace eos::frontend {

namespace {

void enterGameplay(UiState &ui, const game::Game &game, Modal modal) {
  const auto humans = game::queries::topBar(game, 0).humanPlayers;
  ui.screen = Screen::Gameplay;
  ui.tab = Tab::Stations;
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

std::string defaultSlotName(std::size_t slot, SlotType type) {
  const auto number = std::to_string(slot + 1);
  switch (type) {
  case SlotType::Human:
    return "Player " + number;
  case SlotType::Computer:
    return "Apple " + number;
  case SlotType::Off:
    break;
  }
  return "New Player";
}

SetupForm newSetupForm() {
  SetupForm form;
  for (std::size_t s = 0; s < 4; ++s) {
    form.slots[s].type = s == 0 ? SlotType::Human : SlotType::Off;
    form.slots[s].name = defaultSlotName(s, form.slots[s].type);
    form.slots[s].color = static_cast<game::PlayerColor>(s);
  }
  return form;
}

void setMission(SetupForm &form, std::size_t mission) {
  form.mission = mission;
  const auto flags = game::missionRuleDefaults(mission);
  form.shuttles = flags.shuttles;
  form.sponsors = flags.sponsors;
  form.ads = flags.ads;
}

void setSlotType(SetupForm &form, std::size_t slot, SlotType type) {
  auto &s = form.slots[slot];
  if (s.name == defaultSlotName(slot, s.type))
    s.name = defaultSlotName(slot, type);
  s.type = type;
}

std::string sanitizeName(const std::string &name) {
  std::string out;
  for (const char c : name) {
    if (c >= ' ' && c <= '~' && out.size() < kNameLimit)
      out.push_back(c);
  }
  return out;
}

bool setupStartable(const SetupForm &form) {
  bool human = false;
  for (const auto &s : form.slots) {
    if (s.type == SlotType::Off)
      continue;
    if (sanitizeName(s.name).empty())
      return false;
    human = human || s.type == SlotType::Human;
  }
  return human;
}

game::SetupGame setupGameOf(const SetupForm &form) {
  game::SetupGame setup;
  setup.mission = form.mission;
  for (std::size_t s = 0; s < 4; ++s) {
    auto &p = setup.players[s];
    p.color = form.slots[s].color;
    switch (form.slots[s].type) {
    case SlotType::Human:
      p.kind = game::PlayerKind::kHuman;
      p.name = sanitizeName(form.slots[s].name);
      break;
    case SlotType::Computer:
      p.kind = game::PlayerKind::kComputer;
      p.name = sanitizeName(form.slots[s].name);
      break;
    case SlotType::Off:
      p.kind = game::PlayerKind::kEmpty;
      break;
    }
  }
  setup.shuttles = form.shuttles;
  setup.sponsors = form.sponsors;
  setup.ads = form.ads;
  setup.seed = form.seed;
  setup.ownTechnologySpread = form.ownTechnologySpread;
  return setup;
}

void setMission(UiState &ui, std::size_t mission) {
  setMission(ui.setup, mission);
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

bool closeTopModal(UiState &ui) {
  if (ui.modal == Modal::None)
    return false;
  if (ui.modal == Modal::ConfirmQuit) {
    ui.modal = ui.modalBeforeQuit;
    ui.modalBeforeQuit = Modal::None;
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
    // 69 02 after Next Quarter (kb/notes/news.md 4.1): the news from item 1.
    ui.modal = game.phase() == game::Phase::kMissionEnd ? Modal::MissionEnd : Modal::News;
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
