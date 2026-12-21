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
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../Intents.hpp"
#include "../imgui/Widgets.hpp"
#include "ActivityFocus.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;

constexpr float kTopBarHeight = 84.0f;
constexpr float kStatusHeight = 28.0f;
// The table is left of the activity detail; the activity grid is below both.
constexpr float kTableWidth = 960.0f;
// Room kept under the table for the activity grid (4 rows) and its caption.
constexpr float kGridReserve = 240.0f;
constexpr ImGuiWindowFlags kPanelFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
    ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings |
    ImGuiWindowFlags_NoBringToFrontOnFocus;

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
    float height,
    const ActivityFocus &focus) {
  constexpr ImGuiTableFlags kFlags = ImGuiTableFlags_ScrollY | ImGuiTableFlags_Borders |
      ImGuiTableFlags_RowBg | ImGuiTableFlags_NoSavedSettings;
  if (!ImGui::BeginTable("##commerceTable", 11, kFlags, ImVec2(kTableWidth, height)))
    return;
  ImGui::TableSetupScrollFreeze(0, 1);
  // The Module column is as wide as the longest module name (plus cell padding).
  float nameWidth = ImGui::CalcTextSize("Module").x;
  for (const auto &row : rows)
    nameWidth = std::max(nameWidth, ImGui::CalcTextSize(row.name.c_str()).x);
  ImGui::TableSetupColumn(
      "Module", ImGuiTableColumnFlags_WidthFixed, nameWidth + 2.0f * ImGui::GetStyle().CellPadding.x + 4.0f);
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
  ImGui::TableHeadersRow();

  // Rows out of view are not submitted.
  ImGuiListClipper clipper;
  clipper.Begin(static_cast<int>(rows.size()));
  while (clipper.Step()) {
    for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
      const auto &row = rows[static_cast<std::size_t>(i)];
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::PushID(static_cast<int>(row.id));
      if (imgui::selectable(row.name, focus.hasModule(row.id)))
        clickModule(ui, row.id);
      ImGui::PopID();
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
      imgui::markTableRow(row.name, focus.hasModule(row.id));
    }
  }
  ImGui::EndTable();
}

void drawActivityGrid(
    const std::vector<q::ActivityInfo> &activities, UiState &ui, const ActivityFocus &focus) {
  std::array<imgui::MatrixCell, 16> cells{};
  for (std::size_t i = 0; i < activities.size() && i < cells.size(); ++i) {
    const auto &a = activities[i];
    cells[i].name = a.name;
    cells[i].value =
        tenthsText(static_cast<std::int64_t>(a.demand), false) + "  " + tenthsText(a.change, true);
    cells[i].colour = bucketColour(a.bucket);
    cells[i].highlight = focus.hasActivity(i);
  }
  const int clicked = imgui::matrix4x4(cells, static_cast<int>(ui.activity));
  if (clicked >= 0 && static_cast<std::size_t>(clicked) < activities.size())
    clickActivity(ui, static_cast<std::size_t>(clicked));
}

// The detail of the selected activity and, when Ads are on, the Advertise panel.
void drawActivityDetail(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<q::ActivityInfo> &activities) {
  if (activities.empty())
    return;
  if (ui.activity >= activities.size())
    ui.activity = 0;
  const auto &a = activities[ui.activity];
  imgui::text(a.name);
  imgui::valueRow("Demand", tenthsText(static_cast<std::int64_t>(a.demand), false));
  imgui::valueRow("Index", tenthsText(a.change, true));

  const auto modules = q::catalogue(game, ui.player);
  std::string names;
  for (const auto id : a.modules) {
    const auto found =
        std::find_if(modules.begin(), modules.end(), [&](const auto &m) { return m.id == id; });
    if (found == modules.end())
      continue;
    if (!names.empty())
      names += ", ";
    names += found->name;
  }
  imgui::text("Modules In Activity");
  imgui::text(names.empty() ? std::string("--") : names);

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
  const ImGuiIO &io = ImGui::GetIO();
  const auto rows = q::commerceRows(game, ui.player);
  const auto activities = q::activities(game, ui.player);
  const bool playerTurn = q::topBar(game, ui.player).phase == game::Phase::kPlayerTurn;

  ImGui::SetNextWindowPos(ImVec2(0.0f, kTopBarHeight));
  ImGui::SetNextWindowSize(
      ImVec2(io.DisplaySize.x, io.DisplaySize.y - kTopBarHeight - kStatusHeight));
  ImGui::Begin("##commerce", nullptr, kPanelFlags);
  ImGui::BeginDisabled(ui.modal != Modal::None);

  std::size_t inCommerce = 0;
  for (const auto &row : rows)
    inCommerce += row.count;
  const ActivityFocus focus = makeActivityFocus(game, ui, activities);
  imgui::text(modulesInHeading("Commerce", inCommerce));
  const float tableHeight = std::max(120.0f, ImGui::GetContentRegionAvail().y - kGridReserve);
  ImGui::BeginGroup();
  drawCommerceTable(ui, out, rows, playerTurn, tableHeight, focus);
  ImGui::EndGroup();
  ImGui::SameLine(0.0f, 24.0f);
  ImGui::BeginGroup();
  drawActivityDetail(game, ui, out, activities);
  ImGui::EndGroup();

  ImGui::Separator();
  imgui::text("Activities");
  drawActivityGrid(activities, ui, focus);
  clearFocusOnEmptyClick(ui);
  ImGui::EndDisabled();
  ImGui::End();
}

} // namespace eos::frontend
