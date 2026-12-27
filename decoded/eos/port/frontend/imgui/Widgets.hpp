#pragma once

#include <cstdint>
#include <string>

#include "../MoneyEntry.hpp"
#include "imgui.h"

// The fields of the screens, and the recorder that tells a check what is on them.
namespace eos::imgui {

// Receives everything a screen shows: each thing that can be pressed by its label, and each text
// as it is drawn (used by Headless).
class Recorder {
public:
  virtual ~Recorder() = default;
  virtual void record(const std::string &label, ImVec2 min, ImVec2 max, bool clickable) = 0;
};

// The recorder that receives the records, or nullptr. Not owned.
void setRecorder(Recorder *recorder);
bool recording();
void record(const std::string &label, ImVec2 lo, ImVec2 hi, bool clickable);

// The text field of a money amount, `width` pixels wide. Typing and focus go to `entry`; Esc in the
// field gives it its last good text again. No field draws its label; it is recorded as that.
void moneyInput(const std::string &label, frontend::MoneyEntry &entry, float width);
// The red outline round the money field `label` drawn at screen position `at`; recorded as
// "<label>##bad".
void markBadField(const std::string &label, ImVec2 at, float width);

// A game seed, a whole number 0-65535: only digits can be typed and a larger number
// becomes 65535, so the field never shows another value than seed (empty while being
// edited counts as 0). Returns true when seed changed.
bool seedInput(const std::string &label, std::uint16_t &seed, float width);

// What a text field of the network screens takes: printable ASCII; capital letters and
// digits; printable ASCII without blanks.
enum class TextKind { kName, kCode, kAddress, kKey };
// A text field of at most `max` characters that only takes what its kind allows; a typed
// letter of a code becomes a capital, and a key is shown as dots. Returns true when value
// changed.
bool textField(
    const std::string &label,
    std::string &value,
    std::size_t max,
    TextKind kind,
    float width);

// Helpers shared with tests.
// The value of a string of digits, at most 65535; 0 when empty.
std::uint16_t parseSeed(const std::string &text);

} // namespace eos::imgui
