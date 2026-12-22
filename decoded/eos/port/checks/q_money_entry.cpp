// The states of a money field (P13 T17), without a window.
#include <string>

#include "../frontend/MoneyEntry.hpp"
#include "Require.hpp"

namespace {

using eos::frontend::MoneyEntry;
using eos::game::CommandCheck;
using eos::model::Megacredits;

const std::string kForm = "Use one decimal place, like 12.5";
const std::string kNone = "Enter an amount first.";
const std::string kOver = "The amount is more than your savings.";

// Stands for the game: savings of 100.0.
CommandCheck answer(const MoneyEntry &entry) {
  const auto ticks = entry.amount().ticks();
  if (ticks == 0)
    return {false, kNone};
  if (ticks > 1000)
    return {false, kOver};
  return {};
}

MoneyEntry::View view(MoneyEntry &entry) {
  return entry.judge(answer(entry));
}

// A focused field with `text` typed into it.
MoneyEntry typed(const std::string &text) {
  MoneyEntry entry;
  entry.setActive(true);
  entry.type(text);
  return entry;
}

bool neutral(const MoneyEntry::View &v) {
  return !v.valid && !v.red && v.message.empty();
}

bool red(const MoneyEntry::View &v, const std::string &message) {
  return !v.valid && v.red && v.message == message;
}

} // namespace

int main() {
  // A new field is not edited: disabled, not red.
  MoneyEntry fresh;
  EOS_REQUIRE(fresh.text() == "0.0" && neutral(view(fresh)));

  // Good.
  for (const char *text : {"12", "12.5", ".5", "100.0"}) {
    auto entry = typed(text);
    const auto v = view(entry);
    EOS_REQUIRE(v.valid && !v.red && v.message.empty());
  }

  // Unfinished: neutral while active, red after losing focus, the text kept.
  for (const char *text : {"", "0", "0.0", "12.", "."}) {
    auto entry = typed(text);
    EOS_REQUIRE(neutral(view(entry)));
    entry.setActive(false);
    const std::string s = text;
    EOS_REQUIRE(red(view(entry), !s.empty() && s.back() == '.' ? kForm : kNone));
    EOS_REQUIRE(entry.text() == s);
  }

  // Bad: red at once, and still with the same text without focus.
  for (const char *text : {"12.55", "1.2.3", "1.2.", "-1", "-", "1+2"}) {
    auto entry = typed(text);
    EOS_REQUIRE(red(view(entry), kForm));
    EOS_REQUIRE(entry.amount().ticks() == 0);
    entry.setActive(false);
    EOS_REQUIRE(red(view(entry), kForm) && entry.text() == text);
  }
  for (const char *text : {"100.1", "429496730.0", "99999999999999999999"}) {
    auto entry = typed(text);
    EOS_REQUIRE(red(view(entry), kOver));
  }

  // Esc: the last good text, as it was typed.
  auto entry = typed("7");
  EOS_REQUIRE(view(entry).valid);
  entry.type("7.55");
  EOS_REQUIRE(view(entry).red);
  entry.restore();
  entry.setActive(false);
  EOS_REQUIRE(entry.text() == "7" && entry.amount().ticks() == 70);
  EOS_REQUIRE(view(entry).valid);
  auto untouched = typed("x");
  untouched.restore();
  EOS_REQUIRE(untouched.text() == "0.0" && neutral(view(untouched)));

  // Sent: 0.0 again, disabled and not red until the next edit; Esc does not bring the sent
  // amount back.
  auto sent = typed("50");
  sent.setActive(false);
  EOS_REQUIRE(view(sent).valid);
  sent.sent();
  EOS_REQUIRE(sent.text() == "0.0" && sent.amount().ticks() == 0 && !sent.edited());
  EOS_REQUIRE(neutral(view(sent)));
  sent.restore();
  EOS_REQUIRE(sent.text() == "0.0");
  sent.type("500");
  EOS_REQUIRE(red(view(sent), kOver));

  // A preset is not an edit.
  MoneyEntry preset;
  preset.preset(Megacredits::from_ticks_unchecked(12345));
  EOS_REQUIRE(preset.text() == "1,234.5" && preset.amount().ticks() == 12345);
  EOS_REQUIRE(neutral(view(preset)));
  preset.preset(Megacredits{});
  EOS_REQUIRE(neutral(view(preset)));

  // A price field: 0 is good.
  for (const char *text : {"0", "0.0", "12.5"}) {
    MoneyEntry price(MoneyEntry::Kind::kPrice);
    price.type(text);
    EOS_REQUIRE(price.judge({}).valid);
  }
  // No price yet: neutral while active, then red.
  MoneyEntry empty(MoneyEntry::Kind::kPrice);
  empty.setActive(true);
  empty.type("");
  EOS_REQUIRE(neutral(empty.judge({})));
  empty.setActive(false);
  EOS_REQUIRE(red(empty.judge({}), "Enter a price."));
  // Above the largest Megacredits: bad at once, not cut to the largest.
  MoneyEntry large(MoneyEntry::Kind::kPrice);
  large.setActive(true);
  large.type("429496729.5");
  EOS_REQUIRE(large.judge({}).valid && large.amount().ticks() == 4294967295u);
  large.type("429496729.6");
  EOS_REQUIRE(red(large.judge({}), "The amount is too large."));

  // show(): an untouched field follows the value, an edited one keeps its text, and Esc
  // goes back to the value shown last.
  MoneyEntry shown(MoneyEntry::Kind::kPrice);
  shown.show(Megacredits::from_ticks_unchecked(30));
  EOS_REQUIRE(shown.text() == "3.0" && !shown.edited());
  shown.type("5");
  shown.show(Megacredits::from_ticks_unchecked(40));
  EOS_REQUIRE(shown.text() == "5" && shown.edited() && shown.judge({}).valid);
  shown.restore();
  EOS_REQUIRE(shown.text() == "4.0" && !shown.edited());
  // A price that was sent stays in the field.
  shown.type("6.5");
  shown.sent();
  EOS_REQUIRE(shown.text() == "6.5" && !shown.edited());
  return 0;
}
