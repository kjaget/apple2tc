#include "MoneyFlow.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "../Format.hpp"
#include "../skin/Flow.hpp"
#include "imgui_internal.h"

namespace eos::frontend {

namespace q = eos::game::queries;
using namespace skin;

namespace {

// Slanting lines over a part of the tank: what is about to come or go.
void hatch(ImDrawList *draw, const Box &box, ImU32 colour) {
  draw->PushClipRect(box.lo, box.hi, true);
  const float step = px(11), run = static_cast<float>(std::fmod(ImGui::GetTime() * 12.0, 1000.0));
  for (float x = box.lo.x - box.h() - step + std::fmod(run, step); x < box.hi.x; x += step)
    draw->AddLine(ImVec2(x, box.hi.y), ImVec2(x + box.h(), box.lo.y), colour, px(3.5f));
  draw->PopClipRect();
}

// The tank of cash. `top` is the amount that would fill it.
struct Tank {
  Box shell, inside;
  std::int64_t top;
  float at(std::int64_t ticks) const {
    const double part = std::clamp(static_cast<double>(ticks) / static_cast<double>(top), 0.0, 1.0);
    return inside.hi.y - static_cast<float>(part) * (inside.h() - px(8));
  }
};

void drawTank(ImDrawList *draw, const Tank &tank, const Books &books, std::int64_t move) {
  const auto &c = colours();
  const Box &in = tank.inside;
  piece(draw, Piece::kTank, tank.shell.lo, tank.shell.hi);
  const float level = tank.at(books.cash()), radius = px(look() == Look::kFlightDeck ? 32 : 27);
  const ImU32 light = c.money, deep = lerp(c.money, IM_COL32(120, 34, 0, 255), 0.62f);
  if (books.cash() > 0) {
    const int first = draw->VtxBuffer.Size;
    draw->AddRectFilled(
        ImVec2(in.lo.x, level),
        in.hi,
        IM_COL32_WHITE,
        std::min(radius, in.hi.y - level),
        ImDrawFlags_RoundCornersBottom);
    ImGui::ShadeVertsLinearColorGradientKeepAlpha(
        draw,
        first,
        draw->VtxBuffer.Size,
        ImVec2(0, level),
        ImVec2(0, in.hi.y),
        lerp(light, deep, 0.25f),
        deep);
    // Lights that rise in it.
    const double time = ImGui::GetTime();
    for (int i = 0; i < 14; ++i) {
      const auto t = static_cast<float>(
                     std::fmod(time * (0.05 + 0.012 * (i % 5)) + i * 0.371, 1.0)),
                 across = static_cast<float>(std::fmod(i * 0.618, 1.0));
      const ImVec2 p(
          in.lo.x + px(16) + across * (in.w() - px(32)),
          in.hi.y - px(6) - t * (in.hi.y - level - px(10)));
      if (p.y > level + px(3))
        draw->AddCircleFilled(
            p,
            px(1.4f + 0.5f * static_cast<float>(i % 4)),
            fade(IM_COL32(255, 236, 190, 255), 0.55f * std::sin(t * IM_PI)));
    }
    draw->AddRectFilledMultiColor(
        ImVec2(in.lo.x, level - px(18)),
        ImVec2(in.hi.x, level),
        fade(light, 0),
        fade(light, 0),
        fade(light, 0.35f),
        fade(light, 0.35f));
    draw->AddRectFilled(
        ImVec2(in.lo.x, level - px(1)),
        ImVec2(in.hi.x, level + px(3)),
        IM_COL32(255, 240, 200, 255));
  }
  // Where it stood.
  for (const auto ticks : {books.began(), books.before()}) {
    const float y = tank.at(ticks);
    for (float x = in.lo.x + px(4); x < in.hi.x - px(4); x += px(14))
      draw->AddRectFilled(
          ImVec2(x, y),
          ImVec2(std::min(x + px(8), in.hi.x), y + std::max(1.0f, px(1.6f))),
          y > level ? IM_COL32(40, 14, 0, 150) : IM_COL32(230, 240, 250, 130));
  }
  if (move != 0) {
    const float then = tank.at(books.cash() + move);
    if (move < 0) {
      draw->AddRectFilled(ImVec2(in.lo.x, level), ImVec2(in.hi.x, then), IM_COL32(8, 6, 4, 150));
      hatch(draw, {ImVec2(in.lo.x, level), ImVec2(in.hi.x, then)}, fade(kSpendLight, 0.55f));
    } else {
      hatch(draw, {ImVec2(in.lo.x, then), ImVec2(in.hi.x, level)}, fade(kEarnLight, 0.60f));
    }
    draw->AddRectFilled(
        ImVec2(in.lo.x, then - px(1)), ImVec2(in.hi.x, then + px(2)), IM_COL32_WHITE);
  }
  piece(draw, Piece::kTankFront, tank.shell.lo, tank.shell.hi);
}

// The levels of the tank in figures: plates at its left that point at them, pushed apart where
// they would cover each other.
struct Flag {
  float y;
  std::string caption, value;
  ImU32 colour;
  bool large;
  float mid = 0;
};
void drawFlags(
    ImDrawList *draw,
    std::vector<Flag> flags,
    float right,
    float wide,
    float top,
    float bottom) {
  float need = 0;
  for (const auto &flag : flags)
    need += px((flag.large ? 62 : 48) + 5);
  const bool tight = need > bottom - top; // less air, so that all of them find a place
  const auto high = [&](const Flag &flag) {
    return px(flag.large ? (tight ? 53 : 62) : (tight ? 41 : 48));
  };
  const float gap = px(tight ? 3 : 5);
  std::stable_sort(
      flags.begin(), flags.end(), [](const Flag &a, const Flag &b) { return a.y < b.y; });
  float next = top;
  for (auto &flag : flags) {
    flag.mid = std::max(flag.y, next + high(flag) * 0.5f);
    next = flag.mid + high(flag) * 0.5f + gap;
  }
  float limit = bottom;
  for (auto flag = flags.rbegin(); flag != flags.rend(); ++flag) {
    flag->mid = std::min(flag->mid, limit - high(*flag) * 0.5f);
    limit = flag->mid - high(*flag) * 0.5f - gap;
  }
  const auto &c = colours();
  for (const auto &flag : flags) {
    const Box box{
        ImVec2(right - wide, std::round(flag.mid - high(flag) * 0.5f)),
        ImVec2(right, std::round(flag.mid + high(flag) * 0.5f))};
    // From the plate to the level.
    const float reach = px(26);
    draw->AddLine(
        ImVec2(box.hi.x, flag.mid),
        ImVec2(box.hi.x + reach, flag.y),
        IM_COL32(0, 4, 12, 160),
        px(4));
    draw->AddLine(ImVec2(box.hi.x, flag.mid), ImVec2(box.hi.x + reach, flag.y), flag.colour, px(2));
    draw->AddCircleFilled(ImVec2(box.hi.x + reach, flag.y), px(4), flag.colour);
    piece(draw, Piece::kInset, box.lo, box.hi);
    draw->AddRectFilled(
        ImVec2(box.hi.x - px(4), box.lo.y + px(5)),
        ImVec2(box.hi.x - px(1), box.hi.y - px(5)),
        flag.colour);
    const float x = box.hi.x - px(12), room = wide - px(20);
    fitText(
        draw,
        Face::kBold,
        16,
        ImVec2(x, box.lo.y + px(tight ? 12 : 15)),
        c.glassDim,
        flag.caption,
        room,
        1);
    fitText(
        draw,
        Face::kFigures,
        flag.large ? (tight ? 27 : 30) : 21,
        ImVec2(x, box.hi.y - px(flag.large ? (tight ? 17 : 21) : (tight ? 12 : 15))),
        flag.colour,
        flag.value,
        room,
        1);
  }
}

// The least width of a stream.
float leastStream() {
  return px(1.8f);
}

std::int64_t receivedOf(const q::CommerceRow &row) {
  return static_cast<std::int64_t>(row.receive.value_or(model::Megacredits{}).ticks());
}

} // namespace

float earnerRowHigh(std::size_t count, float list) {
  const auto rows = static_cast<float>(std::max<std::size_t>(1, count));
  return std::clamp((list - (rows - 1) * earnerRowGap()) / rows, px(50), px(60));
}

float earnerRowGap() {
  return px(5);
}

Spring springOf(float top, float high, float listTop, float listBottom) {
  const float mid = top + high * 0.5f;
  const bool seen = mid > listTop && mid < listBottom;
  return {seen ? mid : std::clamp(mid, listTop + px(4), listBottom - px(4)), high, seen};
}

float trunkWidth(std::int64_t most, float view) {
  // Full width from 1,000 mcr.
  const double part = std::sqrt(static_cast<double>(std::max<std::int64_t>(0, most)) / 10000.0);
  return std::min(px(100) * std::clamp(static_cast<float>(part), 0.35f, 1.0f), view * 0.16f);
}

// The larger of what came in and what it cost. In a damaged state the parts do not add up to them.
std::int64_t largestSum(const Books &books) {
  std::int64_t parts = 0;
  for (const auto &row : books.earners)
    parts += receivedOf(row);
  std::int64_t bills = 0; // a part can be negative: money that comes back
  for (const std::int64_t part :
       {static_cast<std::int64_t>(books.costs.stations.ticks()),
        static_cast<std::int64_t>(books.costs.commerce.ticks()),
        static_cast<std::int64_t>(books.costs.research.ticks())})
    bills += std::max<std::int64_t>(0, part);
  return std::max<std::int64_t>(
      {1, books.earned(), books.spent(), parts, bills, books.profit(), -books.profit()});
}

std::vector<Band>
earnerBands(const Books &books, const std::vector<Spring> &springs, float perTick, float trunkTop) {
  std::vector<Band> bands;
  std::vector<float> wide; // of each in the trunk, as the money is
  float all = 0, largest = 0;
  for (std::size_t i = 0; i < books.earners.size() && i < springs.size(); ++i) {
    const auto received = receivedOf(books.earners[i]);
    if (received <= 0)
      continue;
    bands.push_back({i, 0, 0, 0, 0, springs[i].seen});
    wide.push_back(static_cast<float>(received) * perTick);
    all += wide.back();
    largest = std::max(largest, wide.back());
  }
  if (bands.empty())
    return bands;

  // In the trunk the smallest get the least width, which the others give up.
  const float thin = leastStream(), least = std::min(thin, all / static_cast<float>(bands.size()));
  float above = 0;
  for (const float w : wide)
    above += std::max(0.0f, w - least);
  const float share = above > 0 ? (all - least * static_cast<float>(bands.size())) / above : 0.0f;
  float y = trunkTop;
  for (std::size_t i = 0; i < bands.size(); ++i) {
    bands[i].inTop = y;
    y += least + std::max(0.0f, wide[i] - least) * share;
    bands[i].inBottom = y;
  }

  // At the console all keep their proportions, and the largest stays clear of its row's edges.
  const float room = springs[bands.front().row].high - px(12),
              shrink = std::min(1.0f, room / std::max(largest, 0.001f));
  for (std::size_t i = 0; i < bands.size(); ++i) {
    Band &band = bands[i];
    const float high = band.seen ? std::max(wide[i] * shrink, thin) : thin;
    band.top = springs[band.row].y - high * 0.5f;
    band.bottom = band.top + high;
  }
  // Those of rows that are scrolled away start at the edge of the list, clear of those in view.
  const auto seen = [](const Band &band) { return band.seen; };
  const auto first = std::find_if(bands.begin(), bands.end(), seen);
  if (first == bands.end())
    return bands;
  const auto last = std::find_if(bands.rbegin(), bands.rend(), seen);
  for (auto band = bands.begin(); band != first; ++band) {
    band->bottom = std::min(band->bottom, first->top);
    band->top = band->bottom - thin;
  }
  for (auto band = last.base(); band != bands.end(); ++band) {
    band->top = std::max(band->top, last->bottom);
    band->bottom = band->top + thin;
  }
  return bands;
}

Line bandEdge(float from, float meet, float end, float atConsole, float inTrunk) {
  Line curve = sweep(ImVec2(from, atConsole), ImVec2(meet, inTrunk));
  curve.push_back(ImVec2(end, inTrunk));
  // More points, so that light runs along it evenly.
  Line edge{curve.front()};
  for (std::size_t i = 1; i < curve.size(); ++i) {
    const int parts = i + 1 < curve.size() ? 3 : 12;
    for (int k = 1; k <= parts; ++k)
      edge.push_back(ImLerp(curve[i - 1], curve[i], static_cast<float>(k) / parts));
  }
  return edge;
}

Books booksOf(const game::Game &game, std::size_t player) {
  Books books;
  const auto rows = q::incomeStatement(game, player);
  for (std::size_t i = 0; i < rows.size(); ++i)
    books.income[i] = rows[i].value ? rows[i].value->ticks() : 0;
  books.costs = q::expenses(game, player);
  books.bank = q::bank(game, player);
  for (auto &row : q::commerceRows(game, player)) {
    books.atWork = books.atWork || row.count != 0;
    if (row.countLast != 0)
      books.earners.push_back(std::move(row));
  }
  std::stable_sort(books.earners.begin(), books.earners.end(), [](const auto &a, const auto &b) {
    return a.receive.value_or(model::Megacredits{}) > b.receive.value_or(model::Megacredits{});
  });
  return books;
}

std::string ticksText(std::int64_t ticks) {
  return amountText(model::MegacreditDelta::from_ticks(ticks));
}

void drawMoneyFlow(
    ImDrawList *draw,
    const Books &books,
    const std::vector<Spring> &springs,
    const Moves &moves,
    const std::optional<std::size_t> &hover,
    const Scene &scene) {
  const auto &c = colours();
  const Box &view = scene.view;
  const float w = view.w();
  // The plates of the costs stand at the lower end; the tank above them at the right.
  const float plateHigh = px(80), plateTop = view.hi.y - px(18) - plateHigh,
              top = scene.head.hi.y + px(26);
  Tank tank;
  tank.shell.lo = ImVec2(std::round(view.lo.x + w * 0.54f), top);
  tank.shell.hi = ImVec2(
      std::round(tank.shell.lo.x + std::clamp(w * 0.28f, px(170), px(270))),
      std::round(top + (plateTop - top) * 0.64f));
  const float wall = px(look() == Look::kFlightDeck ? 13 : 9);
  tank.inside = {
      ImVec2(tank.shell.lo.x + wall, tank.shell.lo.y + wall),
      ImVec2(tank.shell.hi.x - wall, tank.shell.hi.y - wall)};
  const std::int64_t move = moves.savings + moves.loans + moves.gift;
  tank.top =
      std::max<std::int64_t>(
          {10, books.before(), books.began(), books.cash(), books.cash() + move, books.all()}) *
      21 / 20;

  const std::int64_t largest = largestSum(books);
  const float broad = trunkWidth(largest, w);
  const double most = static_cast<double>(largest);
  const auto thick = [&](std::int64_t ticks) {
    return static_cast<float>(broad * static_cast<double>(std::max<std::int64_t>(0, ticks)) / most);
  };
  const float thin = leastStream();
  const std::int64_t gain = std::max<std::int64_t>(0, books.profit()),
                     loss = std::max<std::int64_t>(0, -books.profit());
  const float split =
      tank.shell.hi.y + px(16); // what is above it goes into the tank, what is below it falls
  const float meet = view.lo.x + w * 0.27f, part = view.lo.x + w * 0.345f;
  const ImU32 earn = kEarnLight, spend = kSpendLight;

  // Each earner's stream runs on through the trunk, where they lie side by side.
  struct Inflow {
    Line upper, lower;
    float bright, seen;
  };
  std::vector<Inflow> inflows;
  const float trunk = thick(books.earned()), trunkTop = split - thick(gain), from = scene.left.hi.x;
  for (const Band &band : earnerBands(books, springs, static_cast<float>(broad / most), trunkTop))
    inflows.push_back(
        {bandEdge(from, meet, part + 1, band.top, band.inTop),
         bandEdge(from, meet, part + 1, band.bottom, band.inBottom),
         !hover                   ? 0.82f
             : *hover == band.row ? 1.0f
                                  : 0.28f,
         band.seen ? 0.75f : 0.25f});
  for (const auto &in : inflows) {
    Line upper = in.upper, lower = in.lower;
    for (auto &p : upper)
      p.y -= px(2.5f);
    for (auto &p : lower)
      p.y += px(2.5f);
    ribbon(draw, upper, lower, IM_COL32(0, 5, 12, 90), IM_COL32(0, 5, 12, 90));
  }
  for (const auto &in : inflows)
    ribbon(
        draw,
        in.upper,
        in.lower,
        fade(earn, in.seen * in.bright),
        fade(earn, in.bright),
        0.8f,
        -0.5f * (length(in.upper) + length(in.lower)));

  // The costs: three streams that fall on their plates. What the earnings do not cover comes out
  // of the tank.
  struct Cost {
    const char *caption;
    Icon icon;
    std::int64_t ticks;
  };
  const Cost costs[] = {
      {"STATIONS", Icon::kStation, books.costs.stations.ticks()},
      {"COMMERCE", Icon::kCommerce, books.costs.commerce.ticks()},
      {"LABS", Icon::kResearch, books.costs.research.ticks()}};
  const float plateLeft = view.lo.x + w * 0.27f, plateGap = px(10),
              plateWide = (view.hi.x - px(18) - plateLeft - 2 * plateGap) / 3;
  const double fromTank =
      books.spent() > 0 ? static_cast<double>(loss) / static_cast<double>(books.spent()) : 0.0;
  float low = split + thick(books.spent() - loss); // the first plate gets the lowest part
  float drain = tank.shell.lo.x + tank.shell.w() * 0.5f - thick(loss) * 0.5f;
  for (std::size_t i = 0; i < 3; ++i) {
    const float x = plateLeft + static_cast<float>(i) * (plateWide + plateGap);
    const Box plate{
        ImVec2(std::round(x), std::round(plateTop)),
        ImVec2(std::round(x + plateWide), std::round(plateTop + plateHigh))};
    const float t = thick(costs[i].ticks), own = static_cast<float>(t * (1.0 - fromTank)),
                rest = t - own;
    const float land = plate.mid().x - t * 0.5f;
    if (costs[i].ticks > 0 && fromTank < 1.0) {
      const float wide = std::max(own, thin);
      const auto line = spaced(
          fall(ImVec2(part, low - own * 0.5f), ImVec2(land + own * 0.5f, plate.lo.y + px(6))),
          px(6));
      stream(
          draw, line, wide + px(5), wide + px(5), IM_COL32(0, 5, 12, 90), IM_COL32(0, 5, 12, 90));
      stream(draw, line, wide, wide, fade(earn, 0.82f), fade(spend, 0.95f), 0.8f);
    }
    low -= own;
    if (costs[i].ticks > 0 && fromTank > 0.0) {
      const float wide = std::max(rest, thin);
      const auto line = spaced(
          drop(
              ImVec2(drain + rest * 0.5f, tank.shell.hi.y - px(8)),
              ImVec2(land + own + rest * 0.5f, plate.lo.y + px(6))),
          px(6));
      stream(
          draw, line, wide + px(5), wide + px(5), IM_COL32(0, 5, 12, 90), IM_COL32(0, 5, 12, 90));
      stream(draw, line, wide, wide, fade(c.money, 0.95f), fade(spend, 0.95f), 0.8f);
      drain += rest;
    }
    piece(draw, Piece::kCard, plate.lo, plate.hi);
    if (costs[i].ticks > 0)
      draw->AddRectFilled(
          ImVec2(land - px(6), plate.lo.y + px(1)),
          ImVec2(land + t + px(6), plate.lo.y + px(5)),
          spend);
    icon(draw, costs[i].icon, ImVec2(plate.lo.x + px(24), plate.lo.y + px(25)), 22, c.glassDim);
    fitText(
        draw,
        Face::kBold,
        17,
        ImVec2(plate.lo.x + px(44), plate.lo.y + px(25)),
        c.glassDim,
        costs[i].caption,
        plateWide - px(52));
    fitText(
        draw,
        Face::kFigures,
        26,
        ImVec2(plate.hi.x - px(14), plate.lo.y + px(55)),
        costs[i].ticks > 0 ? spend : c.glassDim,
        ticksText(costs[i].ticks),
        plateWide - px(24),
        1);
  }
  // All of them, where no stream passes; the head says it too.
  if (std::none_of(springs.begin(), springs.end(), [&](const Spring &spring) {
        return spring.y > plateTop - px(8);
      })) {
    const Box plate{
        ImVec2(view.lo.x + px(18), std::round(plateTop)),
        ImVec2(std::round(plateLeft - plateGap), std::round(plateTop + plateHigh))};
    piece(draw, Piece::kCard, plate.lo, plate.hi);
    fitText(
        draw,
        Face::kBold,
        17,
        ImVec2(plate.lo.x + px(14), plate.lo.y + px(25)),
        c.glass,
        "COSTS",
        plate.w() - px(24),
        0,
        1.0f);
    fitText(
        draw,
        Face::kFigures,
        32,
        ImVec2(plate.hi.x - px(14), plate.lo.y + px(53)),
        books.spent() > 0 ? spend : c.glassDim,
        ticksText(books.spent()),
        plate.w() - px(24),
        1);
  }

  // The profit rises into the tank.
  if (trunk > 0.0f) {
    const ImVec2 at(meet - px(6), trunkTop - px(24));
    viewText(
        draw,
        Face::kBold,
        17,
        ImVec2(at.x, at.y - px(24)),
        IM_COL32(214, 226, 240, 255),
        "EARNED",
        0,
        1.0f);
    viewText(draw, Face::kFigures, 26, at, c.goodGlass, ticksText(books.earned()));
  }
  if (gain > 0) {
    const float t = thick(gain), inlet = tank.shell.hi.y - px(54) - t * 0.5f;
    const auto line =
        spaced(sweep(ImVec2(part, split - t * 0.5f), ImVec2(tank.shell.lo.x + wall, inlet)), px(6));
    stream(draw, line, t + px(5), t + px(5), IM_COL32(0, 5, 12, 90), IM_COL32(0, 5, 12, 90));
    stream(draw, line, t, t, fade(earn, 0.82f), fade(c.money, 0.95f), 0.8f);
  }
  if (trunk > 0.0f) {
    for (const float x : {meet, part})
      collar(draw, ImVec2(x, trunkTop + trunk * 0.5f), trunk + px(16));
  }

  // The pipes to the bank and to the other players.
  struct Run {
    float to;
    std::int64_t move;
  };
  const Run runs[] = {
      {std::max(moves.savingsAt, scene.head.hi.y + px(24)), moves.savings},
      {moves.loansAt, moves.loans},
      {moves.giftAt, moves.gift}};
  const float to = scene.right.lo.x, room = to - tank.shell.hi.x, step = tank.shell.h() / 4;
  for (std::size_t i = 0; i < 3; ++i) {
    if (runs[i].to <= 0.0f)
      continue;
    const float out = tank.shell.lo.y + step * static_cast<float>(i + 1),
                turn = tank.shell.hi.x + room * (i == 2 ? 0.40f : 0.55f);
    auto line = spaced(
        pipe(
            {ImVec2(tank.shell.hi.x - px(4), out),
             ImVec2(turn, out),
             ImVec2(turn, runs[i].to),
             ImVec2(to + px(2), runs[i].to)},
            px(26)),
        px(6));
    if (runs[i].move > 0)
      std::reverse(line.begin(), line.end());
    tube(
        draw,
        line,
        px(17),
        runs[i].move > 0 ? kEarnLight : c.money,
        runs[i].move != 0 ? 0.95f : 0.0f);
    // The collars at its ends.
    collar(draw, ImVec2(tank.shell.hi.x + px(4), out), px(26));
    collar(draw, ImVec2(to - px(6), runs[i].to), px(26));
  }
  drawTank(draw, tank, books, move);
  std::vector<Flag> flags;
  if (books.began() != books.cash() || move == 0)
    flags.push_back(
        {tank.at(books.began()),
         "QUARTER BEGAN",
         ticksText(books.began()),
         IM_COL32(206, 220, 234, 255),
         false});
  if (books.before() != books.began())
    flags.push_back(
        {tank.at(books.before()),
         "LAST QUARTER",
         ticksText(books.before()),
         IM_COL32(150, 168, 186, 255),
         false});
  flags.push_back({tank.at(books.cash()), "CASH NOW", ticksText(books.cash()), c.money, true});
  if (move != 0)
    flags.push_back(
        {tank.at(books.cash() + move),
         move < 0 ? "WILL BE LEFT" : "WILL BE THERE",
         ticksText(books.cash() + move),
         IM_COL32_WHITE,
         true});
  drawFlags(
      draw,
      std::move(flags),
      tank.shell.lo.x - px(14),
      std::min(px(158), tank.shell.lo.x - px(14) - part + px(20)),
      tank.shell.lo.y - px(4),
      tank.shell.hi.y - px(54) - (gain > 0 ? thick(gain) + px(10) : 0.0f));
  // Before anything was earned.
  if (books.earned() == 0) {
    const float left = view.lo.x + px(18), mid = tank.shell.lo.y + tank.shell.h() * 0.60f;
    const auto words = books.atWork ? "Modules in commerce earn at the end of the quarter."
                                    : "Set a module to Commerce on the Stations page.";
    const float size = 20.0f *
        std::min(1.0f, (part + px(60) - left) / std::max(1.0f, width(Face::kBody, 20, words)));
    viewText(
        draw,
        Face::kHead,
        24,
        ImVec2(left, mid),
        IM_COL32(240, 246, 252, 255),
        "NOTHING EARNED YET",
        0,
        1.0f);
    viewText(
        draw, Face::kBody, size, ImVec2(left, mid + px(32)), IM_COL32(200, 216, 232, 255), words);
  }
}

} // namespace eos::frontend
