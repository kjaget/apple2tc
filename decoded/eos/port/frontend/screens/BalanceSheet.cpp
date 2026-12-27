// The Balance page (P11 T10, 3.6): what each type of module earned at the left, the bank and the
// gifts to other players at the right, and in the view between them where the money went. Every
// number comes from game::queries; every change is an Intents helper.
#include "BalanceSheet.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../game/queries/Calendar.hpp"
#include "../../game/queries/Finance.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/TopBar.hpp"
#include "../../game/queries/Trading.hpp"
#include "../Format.hpp"
#include "../skin/Scene.hpp"
#include "MoneyFlow.hpp"
#include "Parts.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

namespace q = eos::game::queries;
using namespace skin;
using Op = eos::game::finance::BankOperation;
using eos::model::MegacreditDelta;
using eos::model::Megacredits;

std::string moduleLabel(const game::Game &game, std::size_t module) {
  const auto name = q::moduleName(game, module);
  return name.empty() ? "--" : name;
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

// ---- at the left: what each type of module earned
std::vector<Spring> drawEarners(
    UiState &ui,
    const Books &books,
    const Scene &scene,
    std::optional<std::size_t> &hover) {
  const auto &c = colours();
  const auto count = static_cast<float>(books.earners.size());
  Box box = scene.left;
  const float gap = earnerRowGap();
  if (!scene.consoles) // a panel is no longer than what is in it
    box.hi.y =
        std::min(box.hi.y, box.lo.y + px(48 + 74 + 14) + std::max(px(64), count * (px(60) + gap)));
  const float top = scenePart(scene, box, "Last quarter", Icon::kCoin);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float in = px(14), left = box.lo.x + in, right = box.hi.x - in, space = px(8),
              third = (right - left - 2 * space) / 3;
  const auto part = [&](int i) {
    return Box{
        ImVec2(left + static_cast<float>(i) * (third + space), top),
        ImVec2(left + static_cast<float>(i) * (third + space) + third, top + px(62))};
  };
  figure(draw, part(0), "AT FULL USE", ticksText(books.atFullUse()), c.glass);
  figure(draw, part(1), "EARNED", ticksText(books.earned()), c.goodGlass);
  figure(
      draw,
      part(2),
      "USED",
      books.atFullUse() > 0
          ? percent(static_cast<double>(books.earned()) / static_cast<double>(books.atFullUse()))
          : "-",
      c.glass);

  std::vector<Spring> springs;
  const Box list{ImVec2(left, top + px(74)), ImVec2(right, box.hi.y - px(12))};
  if (books.earners.empty()) {
    fitText(
        draw,
        Face::kBody,
        20,
        ImVec2(left + px(4), list.lo.y + px(20)),
        c.dim,
        "No module was in commerce last quarter.",
        right - left - px(8));
    return springs;
  }
  const float high = earnerRowHigh(books.earners.size(), list.h());
  beginRegion("##earners", list);
  draw = ImGui::GetWindowDrawList();
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float wide = ImGui::GetWindowWidth() -
      (ImGui::GetScrollMaxY() > 0 ? ImGui::GetStyle().ScrollbarSize + px(4) : 0.0f);
  for (std::size_t i = 0; i < books.earners.size(); ++i) {
    const auto &row = books.earners[i];
    const ImVec2 lo(origin.x, std::round(origin.y + static_cast<float>(i) * (high + gap))),
        hi(lo.x + wide, std::round(lo.y + high));
    const auto state = hit(row.name + "##earner", lo, hi);
    if (state.hovered)
      hover = i;
    // Its price is set in Commerce. A press by the mouse is told when the button comes up, one by
    // the keyboard without it.
    if ((state.hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) ||
        (state.pressed && !ImGui::IsMouseReleased(ImGuiMouseButton_Left))) {
      ui.tab = Tab::Commerce;
      ui.focus = UiState::Focus::Module;
      ui.focusIndex = row.id;
    }
    piece(draw, state.hovered ? Piece::kTileHot : Piece::kTile, lo, hi);
    modulePicture(
        draw, row.id, {ImVec2(lo.x + px(8), lo.y + px(5)), ImVec2(lo.x + px(70), hi.y - px(5))});
    const auto received = row.receive.value_or(Megacredits{});
    const bool loss = row.profit && row.profit->ticks() < 0;
    const float x = lo.x + px(82), end = hi.x - px(14), one = lo.y + high * 0.32f,
                two = lo.y + high * 0.72f;
    const std::string value = money(received);
    const float valueWide = width(Face::kFigures, 24, value);
    text(
        draw,
        Face::kFigures,
        24,
        ImVec2(end, lo.y + high * 0.5f),
        loss ? kSpendLight : c.goodGlass,
        value,
        1);
    const std::string number = "x" + std::to_string(row.countLast);
    const float room = end - valueWide - px(14) - x, numberWide = width(Face::kFigures, 18, number);
    const float nameWide = std::min(width(Face::kBold, 20, row.name), room - numberWide - px(8));
    fitText(draw, Face::kBold, 20, ImVec2(x, one), c.glass, row.name, room - numberWide - px(8));
    text(draw, Face::kFigures, 18, ImVec2(x + nameWide + px(8), one), c.glassDim, number);
    // How much of what was offered was used.
    const int use = row.usePercent.value_or(0);
    const ImU32 tint = use >= 85 ? kEarnLight
        : use >= 50              ? kSupportLight
                                 : IM_COL32(255, 98, 82, 255);
    const float barEnd = x + std::min(room - px(56), px(170));
    bar(draw,
        ImVec2(x, two - px(6)),
        ImVec2(barEnd, two + px(6)),
        static_cast<float>(use) / 100.0f,
        tint);
    text(
        draw,
        Face::kFigures,
        17,
        ImVec2(barEnd + px(10), two),
        use >= 85 ? c.glassDim : tint,
        std::to_string(use) + "%");
    if (state.hovered)
      ImGui::SetTooltip(
          "%s of %s received (%d%% used)\n%s to operate, %s profit\n"
          "Double click: its price in Commerce",
          value.c_str(),
          money(row.expect.value_or(Megacredits{})).c_str(),
          use,
          money(row.totalOp).c_str(),
          row.profit ? delta(*row.profit).c_str() : "--");
    springs.push_back(springOf(lo.y, hi.y - lo.y, list.lo.y, list.hi.y));
  }
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(wide, count * (high + gap) - gap));
  ImGui::EndChild();
  return springs;
}

// ---- at the right: the bank and the gifts
struct BankRow {
  Op operation;
  const char *id, *action;
  MoneyEntry UiState::*entry;
  int into; // +1: money comes into the tank
};
constexpr BankRow kBankRows[] = {
    {Op::kDeposit, "deposit", "Deposit", &UiState::deposit, -1},
    {Op::kWithdraw, "withdraw", "Withdraw", &UiState::withdraw, 1},
    {Op::kPayLoan, "payloan", "Pay Loan", &UiState::pay, -1},
    {Op::kMakeLoan, "makeloan", "Make Loan", &UiState::borrow, 1}};

// The three keys that fill a field, and the field. Returns where it ends.
float amountField(
    const std::string &id,
    MoneyEntry &entry,
    const std::function<Megacredits(unsigned)> &part,
    float left,
    float mid,
    float field,
    const std::function<bool()> &red) {
  const float key = px(52), half = px(18);
  float x = left;
  for (const auto &[percent, label] :
       {std::pair(25U, "25%"), std::pair(50U, "50%"), std::pair(100U, "Max")}) {
    if (button(
            std::string(label) + "##" + id,
            ImVec2(x, mid - half),
            ImVec2(x + key, mid + half),
            part(percent).ticks() != 0,
            Icon::kNone,
            17))
      entry.preset(part(percent));
    x += key + px(4);
  }
  x += px(4);
  moneyField("Amount##" + id, entry, x, mid, field, true, red);
  return x + field;
}

// One way to move money. Returns what is wrong with the amount, or nothing.
std::string drawBankRow(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const q::Bank &bank,
    const BankRow &row,
    float left,
    float right,
    float mid,
    std::int64_t &move) {
  auto &entry = ui.*row.entry;
  const auto judge = [&] {
    return entry.judge(game.checkBank({ui.player, row.operation, entry.amount()}));
  };
  const float x = amountField(
                      row.id,
                      entry,
                      [&](unsigned percent) { return bankPreset(row.operation, percent, bank); },
                      left,
                      mid,
                      px(118),
                      [&] { return judge().red; }) +
      px(8);
  const auto view = judge();
  if (button(
          row.action,
          ImVec2(x, mid - px(19)),
          ImVec2(right, mid + px(19)),
          view.valid,
          Icon::kNone,
          19)) {
    out.list.push_back(bankCommand(ui.player, row.operation, entry.amount().ticks()));
    entry.sent();
  } else if (view.valid) {
    move += row.into * static_cast<std::int64_t>(entry.amount().ticks());
  }
  return view.red ? view.message : std::string();
}

// How high an account is, in px: a little less where the page is low.
float accountHigh() {
  return ImGui::GetIO().DisplaySize.y < px(1000) ? 158.0f : 178.0f;
}

// Savings or loans: how much, what it brings or costs, and the two ways to change it.
void drawAccount(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const q::Bank &bank,
    bool loans,
    const Box &box,
    std::int64_t &move) {
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const auto &c = colours();
  piece(draw, Piece::kCard, box.lo, box.hi);
  const bool roomy = box.h() > px(170);
  const float left = box.lo.x + px(14), right = box.hi.x - px(14),
              one = box.lo.y + px(roomy ? 26 : 23), two = box.lo.y + px(roomy ? 56 : 49);
  icon(draw, loans ? Icon::kLoan : Icon::kVault, ImVec2(left + px(12), one), 25, c.accent);
  text(
      draw,
      Face::kHead,
      21,
      ImVec2(left + px(34), one),
      c.glass,
      loans ? "LOANS" : "SAVINGS",
      0,
      1.0f);
  text(
      draw,
      Face::kFigures,
      28,
      ImVec2(right, one),
      loans && bank.loans.ticks() != 0 ? c.badGlass : c.glass,
      money(loans ? bank.loans : bank.savings),
      1);
  std::string wrong;
  float y = box.lo.y + px(roomy ? 94 : 82);
  for (std::size_t i = loans ? 2 : 0; i < (loans ? 4 : 2); ++i) {
    const auto said = drawBankRow(game, ui, out, bank, kBankRows[i], left, right, y, move);
    if (wrong.empty())
      wrong = said;
    y += px(roomy ? 48 : 44);
  }
  draw = ImGui::GetWindowDrawList();
  if (!wrong.empty()) {
    icon(draw, Icon::kAlert, ImVec2(left + px(9), two), 18, c.badGlass);
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(left + px(24), two),
        c.badGlass,
        wrong,
        right - left - px(24));
    return;
  }
  const auto interest =
      (loans ? bank.loanInterestNext : bank.savingsInterestNext).value_or(Megacredits{});
  const std::string next = "+" + money(interest) + " next quarter";
  const float nextWide = interest.ticks() != 0 ? width(Face::kBody, 18, next) : 0.0f;
  if (interest.ticks() != 0)
    text(draw, Face::kBody, 18, ImVec2(right, two), loans ? c.badGlass : c.goodGlass, next, 1);
  const std::string terms = std::to_string(loans ? bank.loanRate : bank.savingsRate) +
      "% a quarter" +
      (loans ? ", " + money(bank.loanRoom) + " of " + money(bank.loanLimit) + " left" : "");
  fitText(
      draw,
      Face::kBody,
      18,
      ImVec2(left + px(2), two),
      c.glassDim,
      terms,
      right - left - nextWide - px(12));
}

// The gifts that came and went when the quarter began: a row each, up to three seen at once. What
// the player received stands first.
std::vector<q::LastGift> giftsShown(const game::Game &game, std::size_t player) {
  auto gifts = q::lastGifts(game, player);
  std::stable_partition(
      gifts.begin(), gifts.end(), [](const q::LastGift &gift) { return !gift.given; });
  return gifts;
}
float giftsHigh(std::size_t rows) {
  return rows == 0 ? 0.0f : px(36) + px(23) * static_cast<float>(std::min<std::size_t>(rows, 3));
}

void drawLastGifts(const game::Game &game, const std::vector<q::LastGift> &gifts, const Box &box) {
  const auto &c = colours();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  text(
      draw,
      Face::kBold,
      17,
      ImVec2(box.lo.x + px(2), box.lo.y + px(10)),
      c.dim,
      "GIFTS OF LAST QUARTER",
      0,
      1.0f);
  beginRegion(
      "##lastgifts", {ImVec2(box.lo.x, box.lo.y + px(24)), ImVec2(box.hi.x, box.hi.y - px(10))});
  draw = ImGui::GetWindowDrawList();
  const ImVec2 origin = ImGui::GetCursorScreenPos();
  const float room = ImGui::GetWindowWidth() -
      (ImGui::GetScrollMaxY() > 0 ? ImGui::GetStyle().ScrollbarSize + px(4) : 0.0f),
              high = px(23);
  std::string all;
  for (std::size_t i = 0; i < gifts.size(); ++i) {
    const float y = origin.y + high * static_cast<float>(i), mid = y + high * 0.5f;
    const std::string line = lastGiftLine(game, gifts[i]);
    all += (i == 0 ? "" : "\n") + line;
    icon(
        draw,
        Icon::kArrow,
        ImVec2(origin.x + px(8), mid),
        13,
        gifts[i].given ? c.dim : c.good,
        gifts[i].given ? 1 : 3);
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(origin.x + px(22), mid),
        gifts[i].given ? c.dim : c.ink,
        line,
        room - px(22));
  }
  ImGui::SetCursorScreenPos(origin);
  ImGui::Dummy(ImVec2(room, high * static_cast<float>(gifts.size())));
  if (ImGui::IsWindowHovered())
    ImGui::SetTooltip("%s", all.c_str());
  ImGui::EndChild();
}

constexpr const char *kOneGift =
    "A player receives one technology a quarter, up to D 00.\nOf several, the one that helps most counts.";

void drawTrade(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const q::Bank &bank,
    const Scene &scene,
    const Box &whole,
    Moves &moves) {
  const auto &c = colours();
  const float top = scenePart(scene, whole, "Trade", Icon::kTrade);
  // Where there is little room the choice comes first: fewer gifts are seen at once, and the rule
  // for technologies is only in the hint of the key.
  const bool later = q::giftsArriveNextQuarter(game);
  const bool one = ui.tradeKind == 2 && game.state().play.rules.oneTechnologyGift;
  const auto gifts = giftsShown(game, ui.player);
  const float rest = whole.hi.y - top - px(98 + (ui.tradeKind == 0 ? 84 : 138) + (later ? 36 : 10));
  const bool spelled = one && rest >= px(44) + giftsHigh(gifts.size());
  const auto rows =
      static_cast<std::size_t>(std::clamp((rest - px(spelled ? 80 : 36)) / px(23), 1.0f, 3.0f));
  Box box = whole;
  if (!gifts.empty()) {
    box.hi.y -= giftsHigh(std::min(rows, gifts.size()));
    drawLastGifts(
        game,
        gifts,
        {ImVec2(whole.lo.x + px(14), box.hi.y), ImVec2(whole.hi.x - px(14), whole.hi.y)});
  }
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const float left = box.lo.x + px(14), right = box.hi.x - px(14);
  const auto partners = q::tradePartners(game, ui.player);
  if (partners.empty()) {
    fitText(
        draw,
        Face::kBody,
        20,
        ImVec2(left + px(4), top + px(18)),
        c.dim,
        "No other player to trade with",
        right - left);
    return;
  }
  if (std::find(partners.begin(), partners.end(), ui.partner) == partners.end())
    ui.partner = partners.front();
  // To whom.
  const auto &setups = game.playerSetups();
  const auto count = static_cast<float>(partners.size());
  const float gap = px(6), wide = (right - left - (count - 1) * gap) / count;
  float y = top;
  for (std::size_t i = 0; i < partners.size(); ++i) {
    const auto p = partners[i];
    const ImVec2 lo(left + static_cast<float>(i) * (wide + gap), y), hi(lo.x + wide, y + px(44));
    const auto state = hit(setups[p].name + "##partner" + std::to_string(p), lo, hi);
    if (state.pressed)
      ui.partner = p;
    piece(
        draw,
        ui.partner == p     ? Piece::kTileOn
            : state.hovered ? Piece::kTileHot
                            : Piece::kTile,
        lo,
        hi);
    lamp(draw, ImVec2(lo.x + px(18), (lo.y + hi.y) * 0.5f), 14, playerColour(setups[p].color));
    fitText(
        draw,
        Face::kBold,
        18,
        ImVec2(lo.x + px(34), (lo.y + hi.y) * 0.5f),
        c.glass,
        setups[p].name,
        wide - px(42));
  }
  y += px(52);
  // What.
  constexpr const char *kKinds[] = {"Cash##trade", "Module##trade", "Technology##trade"};
  const float part = (right - left - 2 * px(4)) / 3;
  for (std::size_t i = 0; i < 3; ++i) {
    const float x = left + static_cast<float>(i) * (part + px(4));
    if (segment(
            kKinds[i],
            ImVec2(x, y),
            ImVec2(x + part, y + px(36)),
            ui.tradeKind == i,
            c.accent,
            true,
            18))
      ui.tradeKind = i;
  }
  y += px(46);
  // The key and, where a gift takes its time, a line that says so below what is chosen.
  const float keyTop = box.hi.y - px((later ? 40 : 14) + (spelled ? 44 : 0)) - px(44);
  const Box key{ImVec2(left, keyTop), ImVec2(right, keyTop + px(44))},
      body{ImVec2(left, y), ImVec2(right, keyTop - px(10))};
  if (later) {
    const std::string note = "A gift arrives at the start of next quarter.";
    const float at = ui.tradeKind == 0 ? y + px(58) : key.hi.y + px(16);
    fitText(draw, Face::kBody, 18, ImVec2(left + px(2), at), c.dim, note, right - left);
  }
  if (spelled)
    wrapped(
        draw,
        Face::kBody,
        18,
        ImVec2(left + px(2), key.hi.y + px(later ? 38 : 16)),
        c.dim,
        kOneGift,
        right - left,
        px(21),
        0,
        2);
  const auto nothing = [&](const char *words) {
    fitText(
        draw,
        Face::kBody,
        19,
        ImVec2(left + px(2), body.lo.y + px(18)),
        c.dim,
        words,
        right - left - px(4));
  };
  moves.giftAt = y + px(20);
  if (ui.tradeKind == 0) {
    auto &entry = ui.tradeCash;
    const auto judge = [&] {
      return entry.judge(game.checkTradeCash({ui.player, ui.partner, entry.amount()}));
    };
    const float mid = body.lo.y + px(20);
    const float x = amountField(
                        "tradecash",
                        entry,
                        [&](unsigned percent) { return bankPreset(Op::kDeposit, percent, bank); },
                        left + px(14),
                        mid,
                        px(118),
                        [&] { return judge().red; }) +
        px(8);
    const auto view = judge();
    if (view.red) {
      const float at = mid + px(later ? 62 : 38);
      icon(draw, Icon::kAlert, ImVec2(left + px(11), at), 18, c.bad);
      fitText(
          draw,
          Face::kBody,
          18,
          ImVec2(left + px(26), at),
          c.bad,
          view.message,
          right - left - px(26));
    }
    if (button(
            "Trade Cash",
            ImVec2(x, mid - px(19)),
            ImVec2(right - px(14), mid + px(19)),
            view.valid,
            Icon::kNone,
            19)) {
      out.list.push_back(trade(TradeKind::kCash, ui.player, ui.partner, entry.amount().ticks()));
      entry.sent();
    } else if (view.valid) {
      moves.gift = -static_cast<std::int64_t>(entry.amount().ticks());
    }
  } else if (ui.tradeKind == 1) {
    const auto modules = q::tradableModules(game, ui.player);
    if (ui.tradeModule &&
        std::find(modules.begin(), modules.end(), *ui.tradeModule) == modules.end())
      ui.tradeModule.reset();
    if (modules.empty())
      nothing("No module is ready on the shuttles to give away.");
    beginRegion("##trademodules", body);
    draw = ImGui::GetWindowDrawList();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float room = ImGui::GetWindowWidth() -
        (ImGui::GetScrollMaxY() > 0 ? ImGui::GetStyle().ScrollbarSize + px(4) : 0.0f),
                each = (room - gap) * 0.5f, high = px(54);
    for (std::size_t i = 0; i < modules.size(); ++i) {
      const auto m = modules[i];
      const ImVec2 lo(
          origin.x + static_cast<float>(i % 2) * (each + gap),
          origin.y + static_cast<float>(i / 2) * (high + gap)),
          hi(lo.x + each, lo.y + high);
      const auto state = hit(moduleLabel(game, m) + "##trademodule" + std::to_string(m), lo, hi);
      if (state.pressed)
        ui.tradeModule = m;
      piece(
          draw,
          ui.tradeModule == m ? Piece::kTileOn
              : state.hovered ? Piece::kTileHot
                              : Piece::kTile,
          lo,
          hi);
      modulePicture(
          draw, m, {ImVec2(lo.x + px(8), lo.y + px(5)), ImVec2(lo.x + px(62), hi.y - px(5))});
      fitText(
          draw,
          Face::kBold,
          19,
          ImVec2(lo.x + px(72), (lo.y + hi.y) * 0.5f),
          c.glass,
          moduleLabel(game, m),
          each - px(80));
    }
    ImGui::SetCursorScreenPos(origin);
    ImGui::Dummy(ImVec2(room, static_cast<float>((modules.size() + 1) / 2) * (high + gap)));
    ImGui::EndChild();
    if (button("Trade Module", key.lo, key.hi, ui.tradeModule.has_value(), Icon::kTrade, 20))
      out.list.push_back(trade(TradeKind::kModule, ui.player, ui.partner, *ui.tradeModule));
  } else {
    const auto technologies = q::tradableTechnologies(game, ui.player, ui.partner);
    const bool chosen = std::any_of(technologies.begin(), technologies.end(), [&](const auto &t) {
      return t.technology == ui.tradeTechnology;
    });
    if (technologies.empty())
      nothing("You are ahead of this player in no technology.");
    beginRegion("##tradetechnologies", body);
    draw = ImGui::GetWindowDrawList();
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float room = ImGui::GetWindowWidth() -
        (ImGui::GetScrollMaxY() > 0 ? ImGui::GetStyle().ScrollbarSize + px(4) : 0.0f),
                high = px(38);
    float at = origin.y;
    for (const auto &t : technologies) {
      const ImVec2 lo(origin.x, at), hi(origin.x + room, at + high);
      const float mid = (lo.y + hi.y) * 0.5f;
      const auto state = hit(t.name + "##tradetech" + std::to_string(t.technology), lo, hi);
      if (state.pressed)
        ui.tradeTechnology = t.technology;
      piece(
          draw,
          t.technology == ui.tradeTechnology ? Piece::kTileOn
              : state.hovered                ? Piece::kTileHot
                                             : Piece::kTile,
          lo,
          hi);
      fitText(draw, Face::kBold, 19, ImVec2(lo.x + px(14), mid), c.glass, t.name, room - px(230));
      // From the partner's level to the player's.
      text(
          draw,
          Face::kFigures,
          19,
          ImVec2(hi.x - px(14), mid),
          c.goodGlass,
          levelText(static_cast<char>(t.offered.letter), t.offered.number),
          1);
      icon(draw, Icon::kArrow, ImVec2(hi.x - px(88), mid), 13, c.glassDim, 1);
      text(
          draw,
          Face::kFigures,
          19,
          ImVec2(hi.x - px(106), mid),
          c.glassDim,
          levelText(static_cast<char>(t.partner.letter), t.partner.number),
          1);
      at += high + px(4);
    }
    ImGui::SetCursorScreenPos(origin);
    ImGui::Dummy(ImVec2(room, at - origin.y));
    ImGui::EndChild();
    if (button("Trade Technology", key.lo, key.hi, chosen, Icon::kTrade, 20))
      out.list.push_back(trade(TradeKind::kTechnology, ui.player, ui.partner, ui.tradeTechnology));
    if (one && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
      ImGui::SetTooltip("%s", kOneGift);
  }
}

Moves drawBank(
    const game::Game &game,
    UiState &ui,
    Intents &out,
    const Books &books,
    const Scene &scene) {
  Moves moves;
  const Box &side = scene.right;
  const float high = px(accountHigh()), split = side.lo.y + 2 * high + px(48 + 10 + 14);
  const Box bank{side.lo, ImVec2(side.hi.x, split)};
  const float top = scenePart(scene, bank, "Bank", Icon::kVault), left = side.lo.x + px(14),
              right = side.hi.x - px(14);
  const Box savings{ImVec2(left, top), ImVec2(right, top + high)};
  const Box loans{ImVec2(left, savings.hi.y + px(10)), ImVec2(right, savings.hi.y + px(10) + high)};
  drawAccount(game, ui, out, books.bank, false, savings, moves.savings);
  drawAccount(game, ui, out, books.bank, true, loans, moves.loans);
  moves.savingsAt = savings.mid().y;
  moves.loansAt = loans.mid().y;
  Box trades{ImVec2(side.lo.x, split + scene.gap), side.hi};
  if (!scene.consoles && ui.tradeKind == 0) // a panel is no longer than what is in it
    trades.hi.y = std::min(
        trades.hi.y,
        trades.lo.y + px(q::giftsArriveNextQuarter(game) ? 266 : 236) +
            giftsHigh(giftsShown(game, ui.player).size()));
  drawTrade(game, ui, out, books.bank, scene, trades, moves);
  return moves;
}

void drawHead(const Books &books, const q::TopBar &bar, const Scene &scene) {
  const auto &c = colours();
  sceneHead(scene);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const Box &box = scene.head;
  const bool plate = !scene.consoles;
  const ImU32 ink = plate ? c.ink : IM_COL32(240, 246, 252, 255),
              dim = plate ? c.dim : IM_COL32(176, 196, 214, 255);
  const float x = box.lo.x + px(18), right = box.hi.x - px(18), ranks = px(232);
  // What can be spent.
  float y = box.lo.y + px(22);
  const auto line = [&](const char *name, std::int64_t ticks, bool sum) {
    text(
        draw, sum ? Face::kBold : Face::kBody, 18, ImVec2(right - ranks, y), sum ? ink : dim, name);
    text(
        draw,
        Face::kFigures,
        sum ? 22 : 20,
        ImVec2(right, y),
        sum ? (plate ? c.warn : c.money) : ink,
        ticksText(ticks),
        1);
    y += px(23);
  };
  line("Cash", books.cash(), false);
  line("Savings", books.savings(), false);
  line("Can be borrowed", books.room(), false);
  draw->AddRectFilled(ImVec2(right - ranks, y - px(9)), ImVec2(right, y - px(8)), fade(dim, 0.6f));
  y += px(5);
  line("Within reach", books.all(), true);
  const float room = right - ranks - px(24) - x;
  if (bar.quarter <= 1) {
    text(draw, Face::kHead, 30, ImVec2(x, box.lo.y + px(28)), ink, "FIRST QUARTER");
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(x, box.lo.y + px(64)),
        dim,
        "What comes in and what it costs",
        room);
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(x, box.lo.y + px(88)),
        dim,
        "is booked when the quarter ends.",
        room);
    return;
  }
  const bool loss = books.profit() < 0;
  const std::string word = loss ? "LOSS" : "PROFIT";
  text(draw, Face::kHead, 30, ImVec2(x, box.lo.y + px(28)), ink, word);
  const float wordWide = width(Face::kHead, 30, word) + px(18);
  fitText(
      draw,
      Face::kReadout,
      38,
      ImVec2(x + wordWide, box.lo.y + px(28)),
      loss ? (plate ? c.bad : c.badGlass) : (plate ? c.good : c.goodGlass),
      delta(MegacreditDelta::from_ticks(books.profit())),
      room - wordWide);
  const auto when = q::dateOf(static_cast<std::uint8_t>(bar.quarter - 1));
  fitText(draw, Face::kBody, 18, ImVec2(x, box.lo.y + px(64)), dim, "in " + date(when), room);
  fitText(
      draw,
      Face::kBody,
      18,
      ImVec2(x, box.lo.y + px(88)),
      dim,
      ticksText(books.earned()) + " earned, " + ticksText(books.spent()) + " to operate",
      room);
}

} // namespace

void drawBalanceSheet(const game::Game &game, UiState &ui, Intents &out) {
  const auto books = booksOf(game, ui.player);
  const bool narrow = ImGui::GetIO().DisplaySize.x < px(1800);
  const Scene page =
      beginScene("##balance", chosenPlace(game, ui), narrow ? 404 : 440, narrow ? 490 : 520, 118);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  // The streams lie under the consoles, but where they go is known only when those are drawn.
  std::optional<std::size_t> hover;
  draw->ChannelsSplit(2);
  draw->ChannelsSetCurrent(1);
  sceneSides(page);
  const auto springs = drawEarners(ui, books, page, hover);
  const auto moves = drawBank(game, ui, out, books, page);
  draw->ChannelsSetCurrent(0);
  drawMoneyFlow(draw, books, springs, moves, hover, page);
  draw->ChannelsMerge();
  drawHead(books, q::topBar(game, ui.player), page);
  endScene();
}

} // namespace eos::frontend
