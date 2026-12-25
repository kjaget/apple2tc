#pragma once

namespace eos::app {

// The version of the port. The network Hello sends it: two builds with other versions do not
// play together (P17 3.5).
inline constexpr const char *kVersion = "0.2";

} // namespace eos::app
