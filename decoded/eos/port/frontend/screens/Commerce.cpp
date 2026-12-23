// Commerce screen (P11 T11, 3.6 "F3 Commerce"). Every number comes from
// game::queries; every change is an Intents helper.
#include "Commerce.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <optional>
#include <string>
#include <vector>

#include "../../game/queries/Activities.hpp"
#include "../../game/queries/Advertising.hpp"
#include "../../game/queries/Commerce.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../Intents.hpp"
#include "../imgui/Layout.hpp"
#include "../imgui/Widgets.hpp"
#include "ActivityPanel.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;

// The step buttons of the Price column. One tick is 0.1 mcr, so 1.0 mcr is 10 ticks.
struct ChargeStep {
  const char *caption;
  bool increase;
  std::uint32_t ticks;
};
constexpr ChargeStep kChargeSteps[] = {
    {"-1.0", false, 10},
    {"-0.1", false, 1},
    {"+0.1", true, 1},
    {"+1.0", true, 10},
};

// Wider than the shared width: the table shows this quarter and last quarter.
constexpr float kCommerceTableWidth = 1048.0f;
constexpr float kPaneGap = 12.0f;
// Behind last quarter's cells.
constexpr ImU32 kLastQuarterFill = IM_COL32(120, 150, 200, 36);

// Design text: the game's strings are Pamphlet, NwsPapr, Magazine, Radio,
// Televsn, Holovsn, Orbital (P11 3.6).
constexpr const char *kAdNames[7] = {
    "Pamphlet",
    "Newspaper",
    "Magazine",
    "Radio",
    "Television",
    "Holovision",
    "Orbital",
};

// A demand index or its change in tenths: 2000 is "200.0".
std::string tenthsText(std::int64_t value, bool withSign) {
  const std::uint64_t magnitude =
      value < 0 ? static_cast<std::uint64_t>(-(value + 1)) + 1 : static_cast<std::uint64_t>(value);
  std::string sign;
  if (value < 0)
    sign = "-";
  else if (withSign)
    sign = "+";
  return sign + std::to_string(magnitude / 10) + "." + std::to_string(magnitude % 10);
}

// P11 3.6: Up over 10% green, Up or Even teal, Down amber, Down over 10% red.
ImU32 bucketColour(q::DemandBucket bucket) {
  switch (bucket) {
  case q::DemandBucket::kUpOver10:
    return IM_COL32(40, 140, 60, 255);
  case q::DemandBucket::kUpOrEven:
    return IM_COL32(30, 120, 120, 255);
  case q::DemandBucket::kDown:
    return IM_COL32(180, 130, 30, 255);
  case q::DemandBucket::kDownOver10:
    return IM_COL32(160, 50, 50, 255);
  }
  return IM_COL32(80, 80, 80, 255);
}

// An optional figure: its money text, or the not-ported "--".
void optionalMoney(const std::optional<eos::model::Megacredits> &value) {
  if (value)
    ImGui::TextUnformatted(money(*value).c_str());
  else
    imgui::notPorted("");
}

// The Price column: a field for the charge and four steps for one module type. Labels carry
// the module id (and the step) so each widget is unique to the headless harness. A typed
// price is sent once the field has lost the input (Enter, or a click anywhere else); a click
// on a step button takes the input first, so the step counts from the typed price.
void drawPrice(UiState &ui, const q::CommerceRow &row, bool playerTurn, Intents &out) {
  auto &entry = ui.price[row.id - eos::model::Player::kFirstCommerceType];
  if (!playerTurn)
    entry = PriceEntry();
  entry.show(row.charge);

  const std::string label = "Price##" + std::to_string(row.id);
  const ImVec2 at = ImGui::GetCursorScreenPos();
  ImGui::PushID(static_cast<int>(row.id));
  ImGui::BeginDisabled(!playerTurn);
  // The column header names the field, so no label is drawn beside it.
  imgui::moneyInput(label, entry, false);
  ImGui::EndDisabled();
  const auto view = entry.judge(game::CommandCheck{});
  if (view.red)
    imgui::markBadField(label, at);
  if (view.valid && entry.edited() && !entry.active()) {
    if (const auto command = chargeTo(ui.player, row.id, row.charge, entry.amount()))
      out.list.push_back(*command);
    entry.sent();
  }

  // Off while the field holds a text that is not a price: no step works on a price the
  // field does not show.
  const bool stepsOn = playerTurn && (!entry.edited() || view.valid);
  for (const auto &s : kChargeSteps) {
    ImGui::SameLine(0.0f, 4.0f);
    const std::string step = std::string(s.caption) + "##charge" + std::to_string(row.id) +
        (s.increase ? "+" : "-") + std::to_string(s.ticks);
    if (imgui::button(step, stepsOn))
      out.list.push_back(setCharge(ui.player, row.id, s.increase, s.ticks));
  }
  if (view.red) {
    ImGui::PushTextWrapPos(0.0f);
    imgui::errorText(view.message);
    ImGui::PopTextWrapPos();
  }
  ImGui::PopID();
}

void drawCommerceTable(
    UiState &ui,
    Intents &out,
    const std::vector<q::CommerceRow> &rows,
    bool playerTurn,
    const ActivityFocus &focus) {
  // An edited field can carry a message, which makes its row taller than the others; the
  // table's clipper assumes rows of one height.
  bool allRows = false;
  for (const auto &entry : ui.price)
    allRows = allRows || entry.edited();
  // The two blocks of the original's screen of one module (op 50, $D4DC-$D58D): in commerce,
  // to operate and the charge now, and "Last Quarter" with its own count and charge, Expect
  // (the income at 100% use), Receive, Total Op and Profit. Expected of this quarter is the
  // port's: the same product with the values now.
  constexpr int kColumns = 12;
  constexpr int kFirstLast = 5; // the first column of last quarter
  const auto setupColumns = [] {
    figureColumn("Modules");
    ImGui::TableSetupColumn("Price", ImGuiTableColumnFlags_WidthFixed, 250.0f);
    figureColumn("To Operate", true);
    figureColumn("Expected", true);
    figureColumn("Modules##last");
    figureColumn("Charged", true);
    figureColumn("Expected##last", true);
    figureColumn("% Use");
    figureColumn("Received", true);
    figureColumn("Total Op", true);
    figureColumn("Profit", true);
  };
  const auto drawCells = [&](const q::CommerceRow &row) {
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(std::to_string(row.count).c_str());
    ImGui::TableSetColumnIndex(2);
    drawPrice(ui, row, playerTurn, out);
    ImGui::TableSetColumnIndex(3);
    ImGui::TextUnformatted(money(row.opCostEach).c_str());
    ImGui::TableSetColumnIndex(4);
    ImGui::TextUnformatted(money(row.expectNow).c_str());
    for (int column = kFirstLast; column < kColumns; ++column) {
      ImGui::TableSetColumnIndex(column);
      ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, kLastQuarterFill);
    }
    ImGui::TableSetColumnIndex(5);
    ImGui::TextUnformatted(std::to_string(row.countLast).c_str());
    ImGui::TableSetColumnIndex(6);
    ImGui::TextUnformatted(money(row.chargedLast).c_str());
    ImGui::TableSetColumnIndex(7);
    optionalMoney(row.expect);
    ImGui::TableSetColumnIndex(8);
    if (row.usePercent)
      ImGui::TextUnformatted((std::to_string(*row.usePercent) + "%").c_str());
    else
      imgui::notPorted("");
    ImGui::TableSetColumnIndex(9);
    optionalMoney(row.receive);
    ImGui::TableSetColumnIndex(10);
    ImGui::TextUnformatted(money(row.totalOp).c_str());
    ImGui::TableSetColumnIndex(11);
    if (row.profit)
      ImGui::TextUnformatted(delta(*row.profit).c_str());
    else
      imgui::notPorted("");
  };
  drawModuleTable(
      "##commerceTable",
      kColumns,
      ui,
      rows,
      focus,
      setupColumns,
      drawCells,
      {{"This quarter", 1, kFirstLast - 1}, {"Last quarter's results", kFirstLast, kColumns - 1}},
      allRows,
      kCommerceTableWidth);
}

// The detail of the selected activity.
void drawCommerceDetail(
    const game::Game &game, UiState &ui, const std::vector<q::ActivityInfo> &activities) {
  drawActivityDetail(game, ui, activities, [](const q::ActivityInfo &a) {
    imgui::valueRow("Demand", tenthsText(static_cast<std::int64_t>(a.demand), false));
    imgui::valueRow("Index", tenthsText(a.change, true));
  });
}

// The Projected pane, between the activity detail and Advertising: the expenses and the total
// income of the coming quarter end, at full use and at last quarter's use.
void drawProjection(const game::Game &game, std::size_t player) {
  const auto figures = q::projection(game, player);
  const std::string expenses = figures.expenses.format();
  const auto net = [&](eos::model::Megacredits income) {
    return delta(eos::model::MegacreditDelta::from_ticks(
        static_cast<std::int64_t>(income.ticks()) - figures.expenses.ticks()));
  };
  const std::array<std::array<std::string, 3>, 4> cells{{
      {"", "100% use", "Last use"},
      {"Income", money(figures.incomeAtFullUse), money(figures.incomeAtLastUse)},
      {"Expenses", expenses, expenses},
      {"Net", net(figures.incomeAtFullUse), net(figures.incomeAtLastUse)},
  }};
  ImGui::BeginChild(
      "##projection", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY);
  imgui::heading("Projected This Quarter");
  ImGui::Separator();
  if (ImGui::BeginTable("##projected", 3, ImGuiTableFlags_NoSavedSettings)) {
    for (const auto &line : cells) {
      ImGui::TableNextRow();
      for (const auto &cell : line) {
        ImGui::TableNextColumn();
        imgui::text(cell);
      }
    }
    ImGui::EndTable();
  }
  imgui::wrappedText("Last use: each type at last quarter's % Use.");
  if (figures.typesWithoutUse != 0)
    imgui::wrappedText(
        "New in commerce, counted as 0: " + std::to_string(figures.typesWithoutUse) +
        (figures.typesWithoutUse == 1 ? " type" : " types"));
  ImGui::EndChild();
}

// The Advertising pane, right of the activity grid; nothing when Ads are off. The ad is for
// the selected activity.
void drawAdvertising(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<q::ActivityInfo> &activities) {
  const auto offers = q::adOffers(game, ui.player);
  if (!offers.enabled || ui.activity >= activities.size())
    return;
  ImGui::BeginChild("##advertising", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
  imgui::heading("Advertising");
  ImGui::Separator();
  imgui::text("Activity: " + activities[ui.activity].name);
  imgui::text("Type of Ad");
  for (std::size_t kind = 0; kind < offers.offers.size(); ++kind) {
    const auto &offer = offers.offers[kind];
    const std::string label =
        std::string(kAdNames[kind]) + "  " + money(offer.price) + " MCr##ad" + std::to_string(kind);
    ImGui::BeginDisabled(!offer.affordable);
    if (imgui::selectable(label, ui.adKind == kind))
      ui.adKind = kind;
    ImGui::EndDisabled();
  }
  const bool canAdvertise = offers.offers[ui.adKind].affordable;
  if (imgui::button("Advertise", canAdvertise))
    out.list.push_back(advertise(ui.player, ui.activity, ui.adKind));
  if (offers.atQuarterEnd) { // the first line beside the button: the page has no height to spare
    ImGui::SameLine();
    imgui::text("Ordered this quarter: " + std::to_string(offers.ordered[ui.activity]));
    imgui::text("Ads take effect when the quarter ends.");
  }
  ImGui::EndChild();
}

} // namespace

void drawCommerce(const game::Game &game, UiState &ui, Intents &out) {
  const auto rows = q::commerceRows(game, ui.player);
  const auto activities = q::activities(game, ui.player);
  const bool playerTurn = q::topBar(game, ui.player).phase == game::Phase::kPlayerTurn;

  imgui::beginPage("##commerce");

  std::size_t inCommerce = 0;
  for (const auto &row : rows)
    inCommerce += row.count;
  const ActivityFocus focus = makeActivityFocus(game, ui, activities);
  imgui::text(modulesInHeading("Commerce", inCommerce));
  ImGui::BeginGroup();
  drawCommerceTable(ui, out, rows, playerTurn, focus);
  ImGui::EndGroup();
  ImGui::SameLine(0.0f, kPaneGap);
  ImGui::BeginGroup();
  // Room for the longest detail (four lines and four modules), so the pane under it does not
  // move with the activity.
  const float paneY = ImGui::GetCursorPosY() + 8.0f * ImGui::GetTextLineHeightWithSpacing();
  drawCommerceDetail(game, ui, activities);
  ImGui::SetCursorPosY(std::max(ImGui::GetCursorPosY(), paneY));
  drawProjection(game, ui.player);
  ImGui::EndGroup();

  // The bottom of the page: the activities on the left half, Advertising on the right.
  ImGui::Separator();
  const float half = ImGui::GetContentRegionAvail().x * 0.5f;
  ImGui::BeginGroup();
  imgui::text("Activities");
  drawActivityGrid(ui, activities, focus, [](const q::ActivityInfo &a, imgui::MatrixCell &cell) {
    cell.value =
        tenthsText(static_cast<std::int64_t>(a.demand), false) + "  " + tenthsText(a.change, true);
    cell.colour = bucketColour(a.bucket);
  });
  ImGui::EndGroup();
  ImGui::SameLine(half);
  drawAdvertising(game, ui, out, activities);
  clearFocusOnEmptyClick(ui);
  imgui::endPage();
}

} // namespace eos::frontend
