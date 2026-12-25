#pragma once

// The build's fingerprint: the first 8 bytes of one SHA-256 over the sources
// (net/fingerprint.cmake). Two builds with the same fingerprint have the same rules and the same
// messages.

#include <array>
#include <cstdint>

namespace eos::net {

using Fingerprint = std::array<std::uint8_t, 8>;

// Defined by the file the build generates from net/fingerprint.cmake.
[[nodiscard]] Fingerprint buildFingerprint() noexcept;

} // namespace eos::net
