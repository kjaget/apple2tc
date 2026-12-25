#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "../MoneyEntry.hpp"
#include "imgui.h"

namespace eos::imgui {

// Receives every labelled widget and text line a screen submits (used by Headless).
class Recorder {
public:
  virtual ~Recorder() = default;
  virtual void record(const std::string &label, ImVec2 min, ImVec2 max, bool clickable) = 0;
};

// The recorder that receives widget records, or nullptr. Not owned.
void setRecorder(Recorder *recorder);

// width 0 sizes the button to its label; otherwise it is exactly width pixels wide.
bool button(const std::string &label, bool enabled = true, float width = 0.0f);
// size.x 0 spans the available width (in a table cell that can exceed the column).
bool selectable(const std::string &label, bool selected, ImVec2 size = ImVec2(0.0f, 0.0f));
// A check box. Returns true when value changed.
bool checkbox(const std::string &label, bool &value);
// One option of a 1-of-N choice: a radio button sized to its label. Returns true when pressed.
// A disabled option is drawn greyed and is not clickable.
bool radio(const std::string &label, bool active, bool enabled = true);
// One colour option of a 1-of-N choice: a square swatch, outlined when chosen. The label
// (text before "##") is the tooltip; the full label identifies the widget.
bool swatch(const std::string &label, ImU32 colour, bool chosen);
void text(const std::string &label);
// A section heading: text in the heading colour, never a selectable item.
void heading(const std::string &label);
// Like text, but wraps at the right edge of the current window or child.
void wrappedText(const std::string &label);
void valueRow(const std::string &label, const std::string &value);
// A value that is not ported: draws "--" with the tooltip "not ported".
void notPorted(const std::string &label);

struct MatrixCell {
  std::string name;
  std::string value;
  ImU32 colour = 0;
  bool highlight = false; // outlined: marked by the cross-highlight
};
// Returns the index of the clicked cell (row-major), or -1.
int matrix4x4(const std::array<MatrixCell, 16> &cells, int selected);

// Call after the last cell of a table row: when marked, the whole row (every column) gets
// a highlight background. The row is recorded as "<label>##markedRow".
void markTableRow(const std::string &label, bool marked);

// A text over the names of a table's columns `first` to `last`.
struct HeaderGroup {
  std::string text;
  int first;
  int last;
};
// The two header rows of a table, instead of TableHeadersRow: the columns' names below and
// the groups' texts above. A name is recorded as "<name>##header" with the room its column
// has for it; what follows a "##" in the name itself is not drawn.
void groupedHeaders(const std::vector<HeaderGroup> &groups);

// The text field of a money amount. Typing and focus go to `entry`; Esc in the field gives it
// its last good text again. Without `showLabel` no name is drawn beside the field.
void moneyInput(const std::string &label, frontend::MoneyEntry &entry, bool showLabel = true);
// The red outline round the money field `label` drawn at screen position `at`; recorded as
// "<label>##bad".
void markBadField(const std::string &label, ImVec2 at);
// A text line in the colour of an error.
void errorText(const std::string &label);

// A game seed, a whole number 0-65535: only digits can be typed and a larger number
// becomes 65535, so the field never shows another value than seed (empty while being
// edited counts as 0). Returns true when seed changed.
bool seedInput(const std::string &label, std::uint16_t &seed);

// What a text field of the network screens takes: printable ASCII; capital letters and
// digits; printable ASCII without blanks.
enum class TextKind { kName, kCode, kAddress };
// A text field of at most `max` characters that only takes what its kind allows; a typed
// letter of a code becomes a capital. Returns true when value changed.
bool textField(const std::string &label, std::string &value, std::size_t max, TextKind kind);

// Helpers shared with tests.
// The value of a string of digits, at most 65535; 0 when empty.
std::uint16_t parseSeed(const std::string &text);

} // namespace eos::imgui
