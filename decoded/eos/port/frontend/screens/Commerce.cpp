// The Commerce page (P11 T11, 3.6): prices with keys, use as bars, the market as a board of tiles.
// Every number comes from game::queries; every change is an Intents helper.
#include "Commerce.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <string>
#include <tuple>
#include <vector>

#include "../../game/queries/Activities.hpp"
#include "../../game/queries/Advertising.hpp"
#include "../../game/queries/Commerce.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../Format.hpp"
#include "../skin/Scene.hpp"
#include "ActivityFocus.hpp"
#include "Parts.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;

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

ImU32 bucketLight(q::DemandBucket bucket) {
  switch (bucket) {
  case q::DemandBucket::kUpOver10:
    return IM_COL32(92, 226, 118, 255);
  case q::DemandBucket::kUpOrEven:
    return IM_COL32(84, 206, 214, 255);
  case q::DemandBucket::kDown:
    return IM_COL32(255, 184, 72, 255);
  case q::DemandBucket::kDownOver10:
    return IM_COL32(255, 98, 82, 255);
  }
  return IM_COL32(150, 150, 150, 255);
}

// The widths of the price keys and of the field between them.
constexpr float kPriceKey = 47.0f, kPriceField = 96.0f, kPriceGap = 4.0f;
constexpr float kPriceWide = 4 * kPriceKey + kPriceField + 4 * kPriceGap;

// One price: the figure in its field between two steps down and two steps up. A typed price is
// sent once the field has lost the input (Enter, or a click anywhere else); a click on a step takes
// the input first, so the step counts from the typed price. Returns what is wrong with the typed
// price, or nothing.
std::string drawPrice(
    UiState &ui,
    const q::CommerceRow &row,
    bool playerTurn,
    Intents &out,
    float left,
    float middle) {
  auto &entry = ui.price[row.id - eos::model::Player::kFirstCommerceType];
  if (!playerTurn)
    entry = PriceEntry();
  entry.show(row.charge);
  const std::string label = "Price##" + std::to_string(row.id);
  const float key = px(kPriceKey), high = px(34), gap = px(kPriceGap), field = px(kPriceField);
  // Off while the field holds a text that is not a price: no step works on a price the field does
  // not show.
  const bool stepsOn = playerTurn && (!entry.edited() || entry.judge(game::CommandCheck{}).valid);
  float x = left;
  for (std::size_t i = 0; i < std::size(kChargeSteps); ++i) {
    const auto &s = kChargeSteps[i];
    if (i == 2) {
      ImGui::PushID(static_cast<int>(row.id));
      moneyField(label, entry, x, middle, field, playerTurn, [&] {
        return entry.judge(game::CommandCheck{}).red;
      });
      ImGui::PopID();
      x += field + gap;
    }
    const std::string step = std::string(s.caption) + "##charge" + std::to_string(row.id) +
        (s.increase ? "+" : "-") + std::to_string(s.ticks);
    if (button(
            step,
            ImVec2(x, middle - high * 0.5f),
            ImVec2(x + key, middle + high * 0.5f),
            stepsOn,
            Icon::kNone,
            18))
      out.list.push_back(setCharge(ui.player, row.id, s.increase, s.ticks));
    x += key + gap;
  }
  const auto view = entry.judge(game::CommandCheck{});
  if (view.valid && entry.edited() && !entry.active()) {
    if (const auto command = chargeTo(ui.player, row.id, row.charge, entry.amount()))
      out.list.push_back(*command);
    entry.sent();
  }
  return view.red ? view.message : std::string();
}

// Where the columns of the table end, in px from its left side. What there is no room for in a
// narrow window goes first: the bar beside the percentage, then what the row cost to run.
struct Columns {
  float picture = 54, name = 194, count = 44, price = 0, operate = 0, expected = 0, line = 0,
        countLast = 0, charged = 0, barFrom = 0, use = 0, received = 0, total = 0, profit = 0,
        end = 0;
  bool bar = true, totalOp = true;
};
Columns columnsFor(float room) {
  const auto lay = [](bool bar, bool totalOp, float name) {
    Columns c;
    c.bar = bar;
    c.totalOp = totalOp;
    c.name = name;
    float x = c.picture + 8 + c.name;
    x = c.count = x + 48;
    c.price = x + 18;
    x = c.price + kPriceWide;
    x = c.operate = x + 82;
    x = c.expected = x + 96;
    c.line = x + 16;
    x = c.countLast = c.line + 48;
    x = c.charged = x + 86;
    c.barFrom = x + 18;
    x = c.use = bar ? c.barFrom + 96 + 58 : x + 74;
    x = c.received = x + 92;
    x = c.total = totalOp ? x + 82 : x;
    x = c.profit = x + 92;
    c.end = x + 8;
    return c;
  };
  for (const auto &[bar, totalOp, name] :
       {std::tuple(true, true, 194.0f),
        std::tuple(true, true, 170.0f),
        std::tuple(false, true, 180.0f),
        std::tuple(false, false, 180.0f)}) {
    const auto c = lay(bar, totalOp, name);
    if (c.end <= room)
      return c;
  }
  return lay(false, false, std::max(110.0f, 180.0f - (lay(false, false, 180.0f).end - room)));
}

void drawTable(
    UiState &ui,
    Intents &out,
    const std::vector<q::CommerceRow> &rows,
    bool playerTurn,
    const ActivityFocus &focus,
    const Box &box) {
  std::size_t count = 0;
  for (const auto &row : rows)
    count += row.count;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float top =
      panel(draw, box.lo, box.hi, "Modules in Commerce: " + std::to_string(count), Icon::kCommerce);
  const auto &c = colours();
  const Box area{ImVec2(box.lo.x + px(12), top), ImVec2(box.hi.x - px(12), box.hi.y - px(12))};
  if (look() == Look::kFlightDeck)
    piece(draw, Piece::kInset, area.lo, area.hi);
  const float x0 = area.lo.x + px(6), bar_ = ImGui::GetStyle().ScrollbarSize + px(4);
  const Columns at = columnsFor((area.w() - px(12) - bar_) / scale());
  // The two halves of the table, and what each column says on two lines.
  const float hy = area.lo.y + px(16), l1 = area.lo.y + px(39), l2 = area.lo.y + px(58);
  const auto group = [&](const char *name, float a, float b, ImU32 colour) {
    const float w = width(Face::kBold, 18, name, 1.5f), mid = x0 + px((a + b) * 0.5f);
    text(draw, Face::kBold, 18, ImVec2(mid, hy), colour, name, 0.5f, 1.5f);
    draw->AddRectFilled(
        ImVec2(x0 + px(a), hy), ImVec2(mid - w * 0.5f - px(10), hy + 1), fade(colour, 0.5f));
    draw->AddRectFilled(
        ImVec2(mid + w * 0.5f + px(10), hy), ImVec2(x0 + px(b), hy + 1), fade(colour, 0.5f));
  };
  group("THIS QUARTER", at.picture + at.name - 8, at.expected, c.accent);
  group("LAST QUARTER", at.line + 14, at.profit, c.glassDim);
  const auto caption = [&](float right, const char *one, const char *two, float align = 1.0f) {
    if (*one != 0)
      text(
          draw,
          Face::kBold,
          16.5f,
          ImVec2(x0 + px(right), *two != 0 ? l1 : l2),
          c.glassDim,
          one,
          align);
    text(draw, Face::kBold, 16.5f, ImVec2(x0 + px(right), l2), c.glassDim, two, align);
  };
  caption(at.picture + 8, "MODULE", "", 0);
  caption(at.count, "NO.", "");
  caption(at.price + kPriceWide * 0.5f, "PRICE", "", 0.5f);
  caption(at.operate, "TO", "OPERATE");
  caption(at.expected, "EXPECTED", "");
  caption(at.countLast, "NO.", "");
  caption(at.charged, "CHARGED", "");
  caption(at.use, "USE", "");
  caption(at.received, "RECEIVED", "");
  if (at.totalOp)
    caption(at.total, "TOTAL", "OP");
  caption(at.profit, "PROFIT", "");

  const float rowH = px(48);
  ImGui::SetCursorScreenPos(ImVec2(area.lo.x + px(2), area.lo.y + px(72)));
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
  ImGui::BeginChild("##commerceTable", ImVec2(area.w() - px(4), area.h() - px(76)));
  ImGui::PopStyleVar();
  draw = ImGui::GetWindowDrawList();
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float wide = ImGui::GetWindowWidth() - ImGui::GetStyle().ScrollbarSize - px(2);
  float y = origin.y;
  bool odd = false;
  // A mark that is new, or that the page is opened with: go to the first row that has it, if none
  // is seen. A press in the table marks a row that is seen.
  const auto markNow = [&] {
    if (ui.focus == UiState::Focus::None)
      return -1;
    return static_cast<int>(ui.focusIndex) * 2 + (ui.focus == UiState::Focus::Module ? 1 : 0);
  };
  int &shown = *ImGui::GetStateStorage()->GetIntRef(ImGui::GetID("##shown"), -1);
  const int wanted = markNow();
  bool seek = wanted >= 0 && (wanted != shown || ImGui::IsWindowAppearing());
  shown = wanted;
  const float seenFrom = ImGui::GetWindowPos().y, seenTo = seenFrom + ImGui::GetWindowHeight();
  float first = -1.0f;
  bool seen = false;
  for (const auto &row : rows) {
    const float mid = y + rowH * 0.5f - 1;
    const ImVec2 lo(origin.x, y), hi(origin.x + wide, y + rowH - px(2));
    const auto state = hit(row.name, lo, ImVec2(x0 + px(at.count - 44), hi.y));
    if (state.pressed) {
      clickModule(ui, row.id);
      shown = markNow();
      seek = false;
    }
    const bool marked = focus.hasModule(row.id);
    if (marked) {
      if (first < 0.0f)
        first = mid - seenFrom;
      seen = seen || (lo.y >= seenFrom && hi.y <= seenTo);
    }
    if (marked || state.hovered)
      draw->AddRectFilled(lo, hi, fade(c.accent, marked ? 0.22f : 0.10f), px(3));
    else if (odd)
      draw->AddRectFilled(lo, hi, IM_COL32(140, 190, 230, 14), px(3));
    if (marked) {
      draw->AddRectFilled(lo, ImVec2(lo.x + px(4), hi.y), c.accent);
      imgui::record(row.name + "##markedModule", lo, hi, false);
    }
    odd = !odd;
    const bool used = row.count != 0 || row.countLast != 0;
    modulePicture(
        draw,
        row.id,
        {ImVec2(x0 + px(4), y + px(3)), ImVec2(x0 + px(at.picture), y + rowH - px(5))},
        used ? 1.0f : 0.45f);
    fitText(
        draw,
        Face::kBold,
        20,
        ImVec2(x0 + px(at.picture + 8), mid),
        used ? c.glass : c.glassDim,
        row.name,
        px(at.name));
    const auto figureAt =
        [&](float right, const std::string &value, ImU32 colour, float size = 21) {
          text(draw, Face::kFigures, size, ImVec2(x0 + px(right), mid), colour, value, 1);
        };
    const ImU32 now = row.count != 0 ? c.glass : fade(c.glassDim, 0.7f),
                then = row.countLast != 0 ? c.glass : fade(c.glassDim, 0.7f);
    figureAt(at.count, std::to_string(row.count), row.count != 0 ? c.accent : now, 24);
    const auto wrong = drawPrice(ui, row, playerTurn, out, x0 + px(at.price), mid);
    if (wrong.empty()) {
      figureAt(at.operate, money(row.opCostEach), now);
      figureAt(at.expected, money(row.expectNow), row.count != 0 ? c.goodGlass : now);
    } else { // the reason stands where the figures would, on two lines if it is long
      const float from = x0 + px(at.price + kPriceWide + 10),
                  room = px(at.line) - px(at.price + kPriceWide + 18);
      const bool one = wrapped(nullptr, Face::kBody, 17, ImVec2(), 0, wrong, room, 0) == 1;
      wrapped(
          draw,
          Face::kBody,
          17,
          ImVec2(from, mid - px(one ? 0 : 10)),
          c.badGlass,
          wrong,
          room,
          px(20),
          0,
          2);
    }
    draw->AddRectFilled(
        ImVec2(x0 + px(at.line), y + px(6)),
        ImVec2(x0 + px(at.line) + 1, hi.y - px(4)),
        fade(c.glassDim, 0.4f));
    figureAt(at.countLast, std::to_string(row.countLast), then);
    figureAt(at.charged, money(row.chargedLast), then);
    const int use = row.countLast != 0 && row.usePercent ? *row.usePercent : 0;
    if (row.countLast != 0) {
      const ImU32 tint = use >= 85 ? IM_COL32(94, 222, 118, 255)
          : use >= 50              ? IM_COL32(255, 184, 72, 255)
                                   : IM_COL32(255, 98, 82, 255);
      if (at.bar)
        bar(draw,
            ImVec2(x0 + px(at.barFrom), mid - px(7)),
            ImVec2(x0 + px(at.barFrom + 90), mid + px(7)),
            static_cast<float>(use) / 100.0f,
            tint);
      figureAt(at.use, std::to_string(use) + "%", at.bar ? then : tint);
      figureAt(at.received, row.receive ? money(*row.receive) : "--", then);
      if (at.totalOp)
        figureAt(at.total, money(row.totalOp), then);
      if (row.profit)
        figureAt(at.profit, delta(*row.profit), row.profit->ticks() < 0 ? c.badGlass : c.goodGlass);
    } else {
      for (const float right : {at.use, at.received, at.total, at.profit})
        figureAt(right, "-", then);
    }
    y += rowH;
  }
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(wide, y - origin.y));
  if (seek && !seen && first >= 0.0f)
    ImGui::SetScrollFromPosY(first, 0.5f);
  ImGui::EndChild();
}

// Returns where the panel ends.
float drawProjection(const game::Game &game, std::size_t player, const Box &box) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  const auto figures = q::projection(game, player);
  const bool news = figures.typesWithoutUse != 0;
  const float end = box.lo.y + px(48 + 2 * 104 + (news ? 30 : 6));
  const float top = panel(draw, box.lo, ImVec2(box.hi.x, end), "This quarter", Icon::kCoin);
  struct Case {
    const char *name;
    eos::model::Megacredits income;
  };
  const Case cases[] = {
      {"AT 100% USE", figures.incomeAtFullUse},
      {news ? "LIKELY" : "AT LAST USE", figures.incomeLikely}};
  const auto expenses = std::max<std::int64_t>(0, figures.expenses.ticks());
  const float most = static_cast<float>(std::max<std::int64_t>(
      {1, expenses, static_cast<std::int64_t>(figures.incomeAtFullUse.ticks())}));
  const float left = box.lo.x + px(14), right = box.hi.x - px(14);
  float y = top;
  for (const auto &line : cases) {
    const auto net = static_cast<std::int64_t>(line.income.ticks()) - figures.expenses.ticks();
    const Box glass{ImVec2(left, y), ImVec2(right, y + px(97))};
    piece(draw, Piece::kInset, glass.lo, glass.hi);
    text(draw, Face::kBold, 18, ImVec2(glass.lo.x + px(14), y + px(21)), c.glassDim, line.name);
    text(
        draw,
        Face::kReadout,
        28,
        ImVec2(glass.hi.x - px(14), y + px(22)),
        net < 0 ? c.badGlass : c.goodGlass,
        delta(eos::model::MegacreditDelta::from_ticks(net)),
        1);
    const auto row =
        [&](const char *name, std::int64_t ticks, const std::string &value, ImU32 tint, float at) {
          text(draw, Face::kBold, 17, ImVec2(glass.lo.x + px(14), y + px(at)), c.glassDim, name);
          bar(draw,
              ImVec2(glass.lo.x + px(94), y + px(at - 7)),
              ImVec2(glass.hi.x - px(98), y + px(at + 7)),
              static_cast<float>(ticks) / most,
              tint);
          text(
              draw, Face::kFigures, 20, ImVec2(glass.hi.x - px(14), y + px(at)), c.glass, value, 1);
        };
    row("INCOME", line.income.ticks(), money(line.income), IM_COL32(94, 222, 118, 255), 52);
    row("COSTS", expenses, figures.expenses.format(), IM_COL32(255, 128, 72, 255), 78);
    y += px(104);
  }
  if (news)
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(left + px(2), y + px(8)),
        c.dim,
        "New in commerce, use estimated: " + std::to_string(figures.typesWithoutUse) +
            (figures.typesWithoutUse == 1 ? " type" : " types"),
        right - left);
  return end;
}

void drawActivity(
    const game::Game &game,
    const UiState &ui,
    const std::vector<q::ActivityInfo> &activities,
    const Box &box) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  if (ui.activity >= activities.size()) {
    panel(draw, box.lo, box.hi);
    return;
  }
  const auto &a = activities[ui.activity];
  const float top = panel(draw, box.lo, box.hi, a.name);
  const float left = box.lo.x + px(14), right = box.hi.x - px(14);
  const ImU32 light = bucketLight(a.bucket);
  const float line = top + px(27);
  piece(draw, Piece::kInset, ImVec2(left, top), ImVec2(right, top + px(54)));
  text(draw, Face::kBold, 18, ImVec2(left + px(14), line), c.glassDim, "DEMAND");
  const std::string change = tenthsText(a.change, true);
  const float changeWide = width(Face::kReadout, 24, change);
  text(draw, Face::kReadout, 24, ImVec2(right - px(14), line), light, change, 1);
  icon(
      draw,
      Icon::kArrow,
      ImVec2(right - px(30) - changeWide, line),
      20,
      light,
      a.change < 0 ? 2 : 0);
  text(
      draw,
      Face::kReadout,
      28,
      ImVec2(right - px(60) - changeWide, line),
      c.glass,
      tenthsText(static_cast<std::int64_t>(a.demand), false),
      1);
  // Which modules serve it, as large as the room below allows.
  float y = top + px(62);
  const float room = box.hi.y - px(12) - y;
  if (room < px(56))
    return;
  const float each = (right - left - px(6) * 2) / 3;
  const bool named = room >= px(96);
  for (std::size_t i = 0; i < a.modules.size() && i < 3; ++i) {
    const ImVec2 lo(left + static_cast<float>(i) * (each + px(6)), y),
        hi(lo.x + each, y + std::min(room, px(150)));
    piece(draw, Piece::kTile, lo, hi);
    modulePicture(
        draw,
        a.modules[i],
        {ImVec2(lo.x + px(8), lo.y + px(7)), ImVec2(hi.x - px(8), hi.y - px(named ? 34 : 7))});
    if (named)
      fitText(
          draw,
          Face::kBody,
          18,
          ImVec2((lo.x + hi.x) * 0.5f, hi.y - px(18)),
          c.glass,
          q::moduleName(game, a.modules[i]),
          each - px(8),
          0.5f);
  }
}

void drawMarket(
    UiState &ui,
    const std::vector<q::ActivityInfo> &activities,
    const ActivityFocus &focus,
    const Box &box) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  const float top = panel(draw, box.lo, box.hi, "Market demand", Icon::kStandings);
  const float gap = px(6), left = box.lo.x + px(14);
  const float w = (box.w() - px(28) - 3 * gap) / 4, h = (box.hi.y - px(14) - top - 3 * gap) / 4;
  for (std::size_t i = 0; i < activities.size() && i < 16; ++i) {
    const auto &a = activities[i];
    const ImVec2 lo(
        left + static_cast<float>(i % 4) * (w + gap), top + static_cast<float>(i / 4) * (h + gap)),
        hi(lo.x + w, lo.y + h);
    const auto state = hit(a.name + "##market", lo, hi);
    if (state.pressed)
      clickActivity(ui, i);
    const bool chosen = activityChosen(ui, i);
    if (chosen)
      imgui::record(a.name + "##chosenActivity", lo, hi, false);
    const ImU32 light = bucketLight(a.bucket);
    piece(draw, chosen ? Piece::kTileOn : state.hovered ? Piece::kTileHot : Piece::kTile, lo, hi);
    draw->AddRectFilledMultiColor(
        ImVec2(lo.x + px(3), lo.y + px(3)),
        ImVec2(hi.x - px(3), hi.y - px(3)),
        fade(light, 0.0f),
        fade(light, 0.26f),
        fade(light, 0.26f),
        fade(light, 0.0f));
    if (focus.hasActivity(i)) {
      draw->AddRect(
          ImVec2(lo.x + px(2), lo.y + px(2)),
          ImVec2(hi.x - px(2), hi.y - px(2)),
          IM_COL32(255, 230, 90, 255),
          px(3),
          0,
          px(2));
      imgui::record(a.name + "##markedActivity", lo, hi, false);
    }
    draw->AddRectFilled(
        ImVec2(lo.x + px(3), lo.y + px(6)), ImVec2(lo.x + px(7), hi.y - px(6)), light);
    const float mid = (lo.y + hi.y) * 0.5f;
    const std::string demand = tenthsText(static_cast<std::int64_t>(a.demand), false);
    text(draw, Face::kFigures, 26, ImVec2(hi.x - px(34), mid), c.glass, demand, 1);
    const float room = w - px(60) - width(Face::kFigures, 26, demand);
    fitText(draw, Face::kBold, 19, ImVec2(lo.x + px(16), mid - px(12)), c.glass, a.name, room);
    text(
        draw,
        Face::kFigures,
        19,
        ImVec2(lo.x + px(16), mid + px(13)),
        light,
        tenthsText(a.change, true));
    const bool strong =
        a.bucket == q::DemandBucket::kUpOver10 || a.bucket == q::DemandBucket::kDownOver10;
    const int turn = a.change < 0 ? 2 : 0;
    icon(draw, Icon::kArrow, ImVec2(hi.x - px(19), mid - (strong ? px(7) : 0)), 16, light, turn);
    if (strong)
      icon(draw, Icon::kArrow, ImVec2(hi.x - px(19), mid + px(7)), 16, light, turn);
  }
}

void drawAdvertising(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const std::vector<q::ActivityInfo> &activities,
    const Box &box) {
  const auto offers = q::adOffers(game, ui.player);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  const float top = panel(draw, box.lo, box.hi, "Advertising", Icon::kAds);
  const float left = box.lo.x + px(14), right = box.hi.x - px(14);
  if (!offers.enabled || ui.activity >= activities.size()) {
    fitText(
        draw,
        Face::kBody,
        20,
        ImVec2(left + px(2), top + px(16)),
        c.dim,
        "There is no advertising in this game.",
        right - left);
    return;
  }
  const float low = px(offers.atQuarterEnd ? 88 : 58), gap = px(6);
  const float w = (right - left - 3 * gap) / 4,
              h = std::min(px(76), (box.hi.y - px(14) - low - top - 2 * gap) / 2);
  for (std::size_t kind = 0; kind < offers.offers.size(); ++kind) {
    const auto &offer = offers.offers[kind];
    const ImVec2 lo(
        left + static_cast<float>(kind % 4) * (w + gap),
        top + static_cast<float>(kind / 4) * (h + gap)),
        hi(lo.x + w, lo.y + h);
    const auto state =
        hit(std::string(kAdNames[kind]) + "##ad" + std::to_string(kind), lo, hi, offer.affordable);
    if (state.pressed)
      ui.adKind = kind;
    const bool chosen = ui.adKind == kind;
    piece(draw, chosen ? Piece::kTileOn : state.hovered ? Piece::kTileHot : Piece::kTile, lo, hi);
    const float fadeBy = offer.affordable ? 1.0f : 0.45f;
    fitText(
        draw,
        Face::kBold,
        19,
        ImVec2(lo.x + px(12), lo.y + h * 0.31f),
        fade(c.glass, fadeBy),
        kAdNames[kind],
        w - px(20));
    text(
        draw,
        Face::kFigures,
        20,
        ImVec2(lo.x + px(12), lo.y + h * 0.69f),
        fade(c.money, fadeBy),
        money(offer.price));
    // How loud it is.
    for (std::size_t k = 0; k < 7; ++k) {
      const float x = hi.x - px(12) - static_cast<float>(7 - k) * px(6),
                  tall = px(5 + 2.8f * static_cast<float>(k));
      draw->AddRectFilled(
          ImVec2(x, hi.y - px(11) - tall),
          ImVec2(x + px(4), hi.y - px(11)),
          k <= kind ? fade(c.accent, fadeBy) : fade(c.glassDim, 0.25f));
    }
  }
  const float y = top + 2 * (h + gap) + px(2);
  const bool can = offers.offers[ui.adKind].affordable;
  if (primary(
          "Advertise " + activities[ui.activity].name + "##advertise",
          ImVec2(left, y),
          ImVec2(right, y + px(50)),
          can,
          Icon::kAds))
    out.list.push_back(advertise(ui.player, ui.activity, ui.adKind));
  if (offers.atQuarterEnd)
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(left + px(2), y + px(69)),
        c.dim,
        "Works when the quarter ends. Ordered so far: " +
            std::to_string(offers.ordered[ui.activity]),
        right - left);
}

} // namespace

void drawCommerce(const game::Game &game, UiState &ui, Intents &out) {
  const auto rows = q::commerceRows(game, ui.player);
  const auto activities = q::activities(game, ui.player);
  const bool playerTurn = q::topBar(game, ui.player).phase == game::Phase::kPlayerTurn;
  const ActivityFocus focus = makeActivityFocus(game, ui, activities);
  const ImVec2 size = ImGui::GetIO().DisplaySize;
  const float top = px(kTopHeight), bottom = size.y - px(kFootHeight), edge = px(12), gap = px(10);
  if (view() ==
      View::kWhole) // behind the panels as on the other pages, though little of it is seen
    drawPlace(ImGui::GetBackgroundDrawList(), chosenPlace(game, ui), ImVec2(0, 0), size);
  else
    page();
  beginFixed("##commerce", {ImVec2(0, top), ImVec2(size.x, bottom)});
  const bool narrow = size.x < px(1800);
  const float low = bottom - edge - px(narrow ? 300 : 330),
              side = size.x - edge - px(narrow ? 372 : 424);
  drawTable(
      ui, out, rows, playerTurn, focus, {ImVec2(edge, top + edge), ImVec2(side - gap, low - gap)});
  const float next =
      drawProjection(game, ui.player, {ImVec2(side, top + edge), ImVec2(size.x - edge, 0)}) + gap;
  drawActivity(game, ui, activities, {ImVec2(side, next), ImVec2(size.x - edge, low - gap)});
  const float ads = size.x - edge - px(narrow ? 560 : 640);
  drawMarket(ui, activities, focus, {ImVec2(edge, low), ImVec2(ads - gap, bottom - edge)});
  drawAdvertising(
      game, ui, out, activities, {ImVec2(ads, low), ImVec2(size.x - edge, bottom - edge)});
  clearFocusOnEmptyClick(ui);
  ImGui::End();
}

} // namespace eos::frontend
