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
class MoneyEntry {
public:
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
  // The action button sent amount().
  void sent() noexcept {
    edited_ = false;
  }
  // Esc: the last good text again.
  void restore();

  // `answer` is the game's check of amount(). A good text becomes the last good one.
  [[nodiscard]] View judge(const game::CommandCheck &answer);

private:
  std::string text_{"0.0"};
  std::string good_{"0.0"};
  bool active_{false};
  bool edited_{false};
};

} // namespace eos::frontend
