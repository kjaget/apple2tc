// Commerce screen (P11 T11, 3.6 "F3 Commerce"). Every number comes from
// game::queries; every change is an Intents helper.
#include "Commerce.hpp"

#include <algorithm>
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

// The Charging buttons. One tick is 0.1 mcr, so 1.0 mcr is 10 ticks.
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

// The Charging column: four steps for one module type. Labels carry the module id
// and the step so each button is unique to the headless harness.
void drawCharging(std::size_t player, const q::CommerceRow &row, bool playerTurn, Intents &out) {
  for (std::size_t step = 0; step < std::size(kChargeSteps); ++step) {
    const auto &s = kChargeSteps[step];
    if (step > 0)
      ImGui::SameLine(0.0f, 4.0f);
    const std::string label = std::string(s.caption) + "##charge" + std::to_string(row.id) +
        (s.increase ? "+" : "-") + std::to_string(s.ticks);
    if (imgui::button(label, playerTurn))
      out.list.push_back(setCharge(player, row.id, s.increase, s.ticks));
  }
}

void drawCommerceTable(
    UiState &ui,
    Intents &out,
    const std::vector<q::CommerceRow> &rows,
    bool playerTurn,
    const ActivityFocus &focus) {
  const auto setupColumns = [] {
    ImGui::TableSetupColumn("In Commerce");
    ImGui::TableSetupColumn("% Use (last qtr)");
    ImGui::TableSetupColumn("Price");
    ImGui::TableSetupColumn("Charging", ImGuiTableColumnFlags_WidthFixed, 240.0f);
    ImGui::TableSetupColumn("Charged (last qtr)");
    ImGui::TableSetupColumn("To Operate");
    ImGui::TableSetupColumn("Total Op");
    ImGui::TableSetupColumn("Expect");
    ImGui::TableSetupColumn("Receive");
    ImGui::TableSetupColumn("Profit");
  };
  const auto drawCells = [&](const q::CommerceRow &row) {
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(std::to_string(row.count).c_str());
    ImGui::TableSetColumnIndex(2);
    if (row.usePercent)
      ImGui::TextUnformatted((std::to_string(*row.usePercent) + "%").c_str());
    else
      imgui::notPorted("");
    ImGui::TableSetColumnIndex(3);
    imgui::text(money(row.charge));
    ImGui::TableSetColumnIndex(4);
    drawCharging(ui.player, row, playerTurn, out);
    ImGui::TableSetColumnIndex(5);
    ImGui::TextUnformatted(money(row.chargedLast).c_str());
    ImGui::TableSetColumnIndex(6);
    ImGui::TextUnformatted(money(row.opCostEach).c_str());
    ImGui::TableSetColumnIndex(7);
    ImGui::TextUnformatted(money(row.totalOp).c_str());
    ImGui::TableSetColumnIndex(8);
    optionalMoney(row.expect);
    ImGui::TableSetColumnIndex(9);
    optionalMoney(row.receive);
    ImGui::TableSetColumnIndex(10);
    if (row.profit)
      ImGui::TextUnformatted(delta(*row.profit).c_str());
    else
      imgui::notPorted("");
  };
  drawModuleTable("##commerceTable", 11, ui, rows, focus, setupColumns, drawCells);
}

// The detail of the selected activity and, when Ads are on, the Advertise panel.
void drawCommerceDetail(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<q::ActivityInfo> &activities) {
  const auto *shown = drawActivityDetail(game, ui, activities, [](const q::ActivityInfo &a) {
    imgui::valueRow("Demand", tenthsText(static_cast<std::int64_t>(a.demand), false));
    imgui::valueRow("Index", tenthsText(a.change, true));
  });
  if (!shown)
    return;

  const auto offers = q::adOffers(game, ui.player);
  if (!offers.enabled)
    return;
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
  ImGui::SameLine(0.0f, 24.0f);
  ImGui::BeginGroup();
  drawCommerceDetail(game, ui, out, activities);
  ImGui::EndGroup();

  ImGui::Separator();
  imgui::text("Activities");
  drawActivityGrid(ui, activities, focus, [](const q::ActivityInfo &a, imgui::MatrixCell &cell) {
    cell.value =
        tenthsText(static_cast<std::int64_t>(a.demand), false) + "  " + tenthsText(a.change, true);
    cell.colour = bucketColour(a.bucket);
  });
  clearFocusOnEmptyClick(ui);
  imgui::endPage();
}

} // namespace eos::frontend
