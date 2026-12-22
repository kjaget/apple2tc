#include "MoneyEntry.hpp"

#include <algorithm>
#include <limits>

#include "../model/Megacredits.hpp"

namespace eos::frontend {

namespace {

constexpr const char *kFormText = "Use one decimal place, like 12.5";
constexpr const char *kTooLargeText = "The amount is too large.";
constexpr const char *kNoPriceText = "Enter a price.";
constexpr std::int64_t kLargest = std::numeric_limits<std::uint32_t>::max();
// Larger whole parts stop growing: far above every amount of the game.
constexpr std::int64_t kWholeCap = 100000000000LL;

// A text ending in a point that only lacks its decimal: "12." or ".".
bool endsInPoint(const std::string &text) {
  if (text.empty() || text.back() != '.')
    return false;
  const auto head = text.substr(0, text.size() - 1);
  std::int64_t ticks = 0;
  return head.empty() || (head.find_first_of(".-") == std::string::npos && parseMoney(head, ticks));
}

// The ticks of a text that is empty (0) or an amount without a sign; false for any other.
bool amountTicks(const std::string &text, std::int64_t &ticks) {
  ticks = 0;
  if (text.empty())
    return true;
  return text.find('-') == std::string::npos && text.back() != '.' && parseMoney(text, ticks);
}

} // namespace

std::string formatMoney(std::int64_t ticks) {
  return eos::model::MegacreditDelta::from_ticks(ticks).format();
}

bool parseMoney(const std::string &s, std::int64_t &ticks) {
  if (s.empty()) {
    return false;
  }
  std::size_t i = 0;
  bool neg = false;
  if (s[0] == '-') {
    neg = true;
    i = 1;
  }
  std::int64_t whole = 0;
  std::size_t digits = 0;
  for (; i < s.size() && ((s[i] >= '0' && s[i] <= '9') || (s[i] == ',' && digits > 0)); ++i) {
    if (s[i] == ',')
      continue; // the thousands separators formatMoney writes
    ++digits;
    whole = std::min(whole * 10 + (s[i] - '0'), kWholeCap);
  }
  std::int64_t frac = 0;
  if (i < s.size() && s[i] == '.') {
    ++i;
    if (i < s.size() && s[i] >= '0' && s[i] <= '9') {
      frac = s[i] - '0';
      ++i;
      ++digits;
    }
  }
  if (digits == 0 || i != s.size()) {
    return false;
  }
  ticks = (whole * 10 + frac) * (neg ? -1 : 1);
  return true;
}

eos::model::Megacredits MoneyEntry::amount() const {
  std::int64_t ticks = 0;
  if (!amountTicks(text_, ticks))
    ticks = 0;
  return eos::model::Megacredits::from_ticks_unchecked(
      static_cast<std::uint32_t>(std::min(ticks, kLargest)));
}

void MoneyEntry::type(const std::string &text) {
  text_ = text;
  edited_ = true;
}

void MoneyEntry::show(eos::model::Megacredits value) {
  good_ = formatMoney(value.ticks());
  if (!edited_ && !active_)
    text_ = good_;
}

void MoneyEntry::preset(eos::model::Megacredits value) {
  text_ = formatMoney(value.ticks());
  edited_ = false;
}

void MoneyEntry::sent() {
  if (kind_ == Kind::kAmount)
    text_ = good_ = formatMoney(0);
  edited_ = false;
}

void MoneyEntry::restore() {
  text_ = good_;
  edited_ = false;
}

MoneyEntry::View MoneyEntry::judge(const game::CommandCheck &answer) {
  View view;
  std::int64_t ticks = 0;
  const bool isAmount = amountTicks(text_, ticks);
  const bool price = kind_ == Kind::kPrice;
  // No amount yet: an empty text, and 0 except for a price.
  const bool none = isAmount && (price ? text_.empty() : ticks == 0);
  const bool tooLarge = price && isAmount && ticks > kLargest;
  const bool unfinished = endsInPoint(text_) || none;
  view.valid = isAmount && !none && !tooLarge && answer.allowed;
  if (view.valid) {
    if (!price)
      good_ = text_; // a price field goes back to the value of show()
    return view;
  }
  view.red = edited_ && !(unfinished && active_);
  if (view.red) {
    if (!isAmount)
      view.message = kFormText;
    else if (tooLarge)
      view.message = kTooLargeText;
    else
      view.message = price && none ? kNoPriceText : answer.reason;
  }
  return view;
}

} // namespace eos::frontend
