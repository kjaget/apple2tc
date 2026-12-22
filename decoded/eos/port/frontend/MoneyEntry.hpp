#pragma once

#include <cstdint>
#include <string>

#include "../game/Game.hpp"

// The state of one money field of the front end. No ImGui.
namespace eos::frontend {

// Megacredits with one decimal; 1 tick = 0.1 mcr.
[[nodiscard]] std::string formatMoney(std::int64_t ticks);
// Reads digits, the thousands separators formatMoney writes and at most one decimal place.
[[nodiscard]] bool parseMoney(const std::string &text, std::int64_t &ticks);

// The text of a field as typed, the last good text and whether the field is active and edited.
// The text is good when it is an amount and the game would accept it; unfinished when it is
// empty, 0 or ends in a point; bad otherwise. A field the user has not edited, or whose
// amount was just sent, is never red.
// A price field (Kind::kPrice) differs: 0 is good, an amount above the largest
// Megacredits is bad, and while not edited it shows the value given to show().
class MoneyEntry {
public:
  enum class Kind { kAmount, kPrice };
  MoneyEntry() = default;
  explicit MoneyEntry(Kind kind) noexcept : kind_(kind) {}

  struct View {
    bool valid{}; // the action button may send amount()
    bool red{};
    std::string message; // why, while red
  };

  [[nodiscard]] const std::string &text() const noexcept {
    return text_;
  }
  // The amount the text says, for the game's check and for the button; 0 when the text is
  // empty or no amount. An amount too large for Megacredits gives its largest value.
  [[nodiscard]] eos::model::Megacredits amount() const;

  // The user changed the text.
  void type(const std::string &text);
  void setActive(bool active) noexcept {
    active_ = active;
  }
  // A preset button (25%, 50%, Max).
  void preset(eos::model::Megacredits value);
  // The value the field stands for now: Esc goes back to it, and a field neither active
  // nor edited shows it.
  void show(eos::model::Megacredits value);
  [[nodiscard]] bool active() const noexcept {
    return active_;
  }
  // The user changed the text and it was neither sent nor taken back.
  [[nodiscard]] bool edited() const noexcept {
    return edited_;
  }
  // The action button sent amount(): an amount field goes back to 0.0, so a second press
  // cannot repeat the action. A price field keeps its text, which is the charge now.
  void sent();
  // Esc: the last good text again.
  void restore();

  // `answer` is the game's check of amount(). A good text becomes the last good one.
  [[nodiscard]] View judge(const game::CommandCheck &answer);

private:
  std::string text_{"0.0"};
  std::string good_{"0.0"};
  Kind kind_{Kind::kAmount};
  bool active_{false};
  bool edited_{false};
};

} // namespace eos::frontend
