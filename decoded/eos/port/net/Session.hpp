#pragma once

// What HostSession and ClientSession share.

#include <cstddef>
#include <cstdint>
#include <string>

#include "../app/Version.hpp"
#include "Messages.hpp"
#include "wire/Frame.hpp"
#include "wire/Link.hpp"

namespace eos::net {

// What a Hello says about a program.
struct BuildInfo {
  std::string version;
  Fingerprint fingerprint{};
};

[[nodiscard]] inline BuildInfo thisBuild() {
  return {app::kVersion, buildFingerprint()};
}

inline void sendMessage(Link &link, ConnId id, const Message &message) {
  link.send(id, encodeFrame(static_cast<std::uint8_t>(typeOf(message)), encode(message)));
}

// A text that the wire takes: at most 255 printable ASCII characters.
[[nodiscard]] inline std::string wireText(std::string text) {
  if (text.size() > 255)
    text.resize(255);
  for (char &c : text) {
    if (c < 0x20 || c > 0x7E)
      c = '?';
  }
  return text;
}

} // namespace eos::net
