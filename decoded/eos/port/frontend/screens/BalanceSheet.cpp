// Balance sheet: Income Summary, EOS Bank and Trading (P11 T10, 3.6 "F2 Balance Sheet").
#include "BalanceSheet.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../game/queries/Finance.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Trading.hpp"
#include "../Format.hpp"
#include "../imgui/Layout.hpp"
#include "../imgui/Widgets.hpp"
#include "ActivityPanel.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using Op = eos::game::finance::BankOperation;
using eos::model::MegacreditDelta;
using eos::model::Megacredits;

// Design captions of the Income Summary rows, in the order of queries::incomeStatement.
constexpr std::array<const char *, q::kIncomeRows> kIncomeCaptions = {
    "Last Quarter Cash",
    "Expected Earnings",
    "Actual Earnings",
    "Operating Expenses",
    "Profit / Loss",
    "This Quarter Cash",
    "Cash Now",
    "Savings",
    "Cash to Loan",
    "Total Cash Available"};

// A zero or positive amount as money; a negative one as a signed delta.
std::string amountText(MegacreditDelta value) {
  if (value.ticks() < 0)
    return delta(value);
  return money(Megacredits::from_ticks_unchecked(static_cast<std::uint32_t>(value.ticks())));
}

void drawIncome(const game::Game &game, std::size_t player) {
  imgui::text("Income Summary");
  const auto rows = q::incomeStatement(game, player);
  for (std::size_t i = 0; i < rows.size(); ++i) {
    const std::string caption = kIncomeCaptions[i];
    if (rows[i].value)
      imgui::valueRow(caption, amountText(*rows[i].value));
    else
      imgui::notPorted(caption);
  }
}

void interestRow(const std::string &label, const std::optional<Megacredits> &interest) {
  if (interest)
    imgui::valueRow(label, money(*interest));
  else
    imgui::notPorted(label);
}

// The message of a red field, beside the row's action button.
void fieldError(const MoneyEntry::View &view) {
  if (!view.red)
    return;
  ImGui::SameLine();
  imgui::errorText(view.message);
}

// One bank operation: the amount field, [25%] [50%] [Max] and the action button.
// Labels after "##" are ids, hidden from the screen, so the rows stay apart.
void drawBankRow(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const q::Bank &bank,
    Op operation,
    const std::string &id,
    const char *action,
    MoneyEntry &entry) {
  const ImVec2 at = ImGui::GetCursorScreenPos();
  imgui::moneyInput("Amount##" + id, entry);
  const std::array<unsigned, 3> presets = {25, 50, 100};
  const std::array<const char *, 3> labels = {"25%", "50%", "Max"};
  for (std::size_t i = 0; i < presets.size(); ++i) {
    ImGui::SameLine();
    if (imgui::button(std::string(labels[i]) + "##" + id))
      entry.preset(bankPreset(operation, presets[i], bank));
  }
  const auto view = entry.judge(game.checkBank({ui.player, operation, entry.amount()}));
  if (view.red)
    imgui::markBadField("Amount##" + id, at);
  ImGui::SameLine();
  if (imgui::button(action, view.valid)) {
    out.list.push_back(bankCommand(ui.player, operation, entry.amount().ticks()));
    entry.sent();
  }
  fieldError(view);
}

void drawBank(const game::Game &game, UiState &ui, Intents &out) {
  const auto bank = q::bank(game, ui.player);
  imgui::text("EOS Bank");
  imgui::valueRow("Cash On Hand", money(bank.cash));
  imgui::valueRow(
      "Savings (" + std::to_string(bank.savingsRate) + "% per quarter)", money(bank.savings));
  interestRow("Savings interest next quarter", bank.savingsInterestNext);
  imgui::valueRow("Loans (" + std::to_string(bank.loanRate) + "% per quarter)", money(bank.loans));
  interestRow("Loan interest next quarter", bank.loanInterestNext);
  imgui::valueRow("Loan Limit", money(bank.loanLimit));
  imgui::valueRow("Loan Room", money(bank.loanRoom));

  drawBankRow(game, ui, out, bank, Op::kDeposit, "deposit", "Deposit", ui.deposit);
  drawBankRow(game, ui, out, bank, Op::kWithdraw, "withdraw", "Withdraw", ui.withdraw);
  drawBankRow(game, ui, out, bank, Op::kPayLoan, "payloan", "Pay Loan", ui.pay);
  drawBankRow(game, ui, out, bank, Op::kMakeLoan, "makeloan", "Make Loan", ui.borrow);
}

std::string moduleLabel(const game::Game &game, std::size_t module) {
  const auto name = q::moduleName(game, module);
  return name.empty() ? "--" : name;
}

void drawTrading(const game::Game &game, UiState &ui, Intents &out) {
  imgui::text("Trading");
  if (q::giftsArriveNextQuarter(game))
    imgui::text("A gift arrives at the start of next quarter.");
  if (game.state().play.rules.oneTechnologyGift)
    imgui::wrappedText(
        "A player receives one technology a quarter, up to D 00. Of several, the one that helps "
        "most counts.");
  const auto partners = q::tradePartners(game, ui.player);
  if (partners.empty()) {
    imgui::text("No other player to trade with");
    return;
  }
  if (std::find(partners.begin(), partners.end(), ui.partner) == partners.end())
    ui.partner = partners.front();

  const auto &setups = game.playerSetups();
  imgui::text("Partner");
  ImGui::SameLine();
  ImGui::SetNextItemWidth(160.0f);
  if (ImGui::BeginCombo("##partner", setups[ui.partner].name.c_str())) {
    for (const auto p : partners) {
      const bool selected = p == ui.partner;
      if (ImGui::Selectable((setups[p].name + "##partner" + std::to_string(p)).c_str(), selected))
        ui.partner = p;
    }
    ImGui::EndCombo();
  }

  // Trade Cash: the amount field, then the button.
  const ImVec2 at = ImGui::GetCursorScreenPos();
  imgui::moneyInput("Amount##tradecash", ui.tradeCash);
  const auto view =
      ui.tradeCash.judge(game.checkTradeCash({ui.player, ui.partner, ui.tradeCash.amount()}));
  if (view.red)
    imgui::markBadField("Amount##tradecash", at);
  ImGui::SameLine();
  if (imgui::button("Trade Cash", view.valid)) {
    out.list.push_back(
        trade(TradeKind::kCash, ui.player, ui.partner, ui.tradeCash.amount().ticks()));
    ui.tradeCash.sent();
  }
  fieldError(view);

  // Trade Module: one of the ready-stock modules.
  const auto modules = q::tradableModules(game, ui.player);
  if (ui.tradeModule && std::find(modules.begin(), modules.end(), *ui.tradeModule) == modules.end())
    ui.tradeModule.reset();
  imgui::text("Module");
  ImGui::SameLine();
  ImGui::SetNextItemWidth(160.0f);
  const std::string moduleCaption = ui.tradeModule ? moduleLabel(game, *ui.tradeModule) : "None";
  if (ImGui::BeginCombo("##trademodule", moduleCaption.c_str())) {
    for (const auto m : modules) {
      const bool selected = ui.tradeModule && *ui.tradeModule == m;
      if (ImGui::Selectable(
              (moduleLabel(game, m) + "##trademodule" + std::to_string(m)).c_str(), selected))
        ui.tradeModule = m;
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine();
  if (imgui::button("Trade Module", ui.tradeModule.has_value()))
    out.list.push_back(trade(TradeKind::kModule, ui.player, ui.partner, *ui.tradeModule));

  // Trade Technology: an activity the player leads the partner in.
  const auto techs = q::tradableTechnologies(game, ui.player, ui.partner);
  const auto selectedTech = std::find_if(techs.begin(), techs.end(), [&](const auto &tech) {
    return tech.technology == ui.tradeTechnology;
  });
  imgui::text("Technology");
  ImGui::SameLine();
  ImGui::SetNextItemWidth(160.0f);
  const std::string techCaption =
      selectedTech != techs.end() ? selectedTech->name : std::string("None");
  if (ImGui::BeginCombo("##tradetech", techCaption.c_str())) {
    for (const auto &tech : techs) {
      const bool selected = tech.technology == ui.tradeTechnology;
      if (ImGui::Selectable(
              (tech.name + "##tradetech" + std::to_string(tech.technology)).c_str(), selected))
        ui.tradeTechnology = tech.technology;
    }
    ImGui::EndCombo();
  }
  ImGui::SameLine();
  if (imgui::button("Trade Technology", selectedTech != techs.end()))
    out.list.push_back(trade(TradeKind::kTechnology, ui.player, ui.partner, ui.tradeTechnology));
}

std::string lastGiftLine(const game::Game &game, const q::LastGift &gift) {
  const auto other = game.playerSetups()[gift.other].name;
  const bool technology = gift.kind == eos::state::Gift::Kind::kTechnology;
  std::string what = "Cash";
  if (technology)
    what = q::nameText(game.state().technologies[gift.item].name.bytes);
  else if (gift.kind == eos::state::Gift::Kind::kModule)
    what = moduleLabel(game, gift.item);
  const std::string level =
      technology ? levelText(static_cast<char>(gift.level.letter), gift.level.number) : "";

  if (!gift.given) {
    std::string line = what + " from " + other;
    if (technology)
      line += ", to " + level;
    else if (gift.kind == eos::state::Gift::Kind::kCash)
      line += ", " + money(gift.amount);
    return line;
  }
  std::string line = what + " to " + other + ": ";
  if (gift.outcome == q::LastGift::Outcome::kOtherHelpedMore)
    return line + "did not count, another gift helped more";
  if (gift.outcome == q::LastGift::Outcome::kNoLongerHelped)
    return line + "did not count, it no longer helped";
  line += "arrived";
  if (technology)
    line += ", " + level;
  else if (gift.kind == eos::state::Gift::Kind::kCash)
    line += ", " + money(gift.amount);
  return line;
}

void drawLastGifts(const game::Game &game, std::size_t player) {
  const auto gifts = q::lastGifts(game, player);
  if (gifts.empty())
    return;
  ImGui::Separator();
  imgui::text("Gifts of last quarter");
  for (const auto &gift : gifts)
    imgui::wrappedText(lastGiftLine(game, gift));
}

} // namespace

void drawBalanceSheet(const game::Game &game, UiState &ui, Intents &out) {
  const ImGuiIO &io = ImGui::GetIO();
  imgui::beginPage("##balance");

  // The wider half: a bank row also holds the message of a bad amount.
  ImGui::BeginChild("##balanceleft", ImVec2(io.DisplaySize.x * 0.55f - 8.0f, 0.0f));
  drawIncome(game, ui.player);
  ImGui::Separator();
  drawBank(game, ui, out);
  ImGui::EndChild();
  ImGui::SameLine();
  ImGui::BeginChild("##balanceright", ImVec2(0.0f, 0.0f));
  drawTrading(game, ui, out);
  drawLastGifts(game, ui.player);
  ImGui::EndChild();

  imgui::endPage();
}

} // namespace eos::frontend
