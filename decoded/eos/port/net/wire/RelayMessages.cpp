#include "RelayMessages.hpp"

#include <array>

#include "Frame.hpp"

namespace eos::net {

namespace {

constexpr std::array<std::uint8_t, 4> kRelayMagic = {'E', 'O', 'S', 'R'};

struct Encode {
  Writer &out;

  void operator()(const RelayHost &m) const {
    out.raw(kRelayMagic);
    out.u16(m.protocol);
    out.text(m.key);
    out.text(m.code);
  }
  void operator()(const RelayJoin &m) const {
    out.raw(kRelayMagic);
    out.u16(m.protocol);
    out.text(m.code);
  }
  void operator()(const RelayReady &) const {}
  void operator()(const RelayPing &m) const {
    out.u32(m.value);
  }
  void operator()(const RelayPong &m) const {
    out.u32(m.value);
  }
  void operator()(const RelayRefused &m) const {
    out.text(m.text);
  }
  void operator()(const GuestOpened &m) const {
    out.u16(m.guest);
    out.text(m.address);
  }
  void operator()(const GuestClosed &m) const {
    out.u16(m.guest);
  }
  void operator()(const GuestFrame &m) const {
    out.u16(m.guest);
    out.blob(m.frame);
  }
};

bool magic(Reader &in) {
  return in.raw<4>() == kRelayMagic && in.ok();
}

std::optional<RelayMessage> read(std::uint8_t type, Reader &in) {
  switch (static_cast<RelayType>(type)) {
  case RelayType::kHost: {
    if (!magic(in))
      return std::nullopt;
    RelayHost m;
    m.protocol = in.u16();
    m.key = in.text(kRelayKeyMin, kRelayKeyMax);
    m.code = in.text(kRelayCodeLength, kRelayCodeLength);
    return m;
  }
  case RelayType::kJoin: {
    if (!magic(in))
      return std::nullopt;
    RelayJoin m;
    m.protocol = in.u16();
    m.code = in.text(kRelayCodeLength, kRelayCodeLength);
    return m;
  }
  case RelayType::kReady:
    return RelayReady{};
  case RelayType::kPing:
    return RelayPing{in.u32()};
  case RelayType::kPong:
    return RelayPong{in.u32()};
  case RelayType::kRefused:
    return RelayRefused{in.text(0, 255)};
  case RelayType::kGuestOpened: {
    GuestOpened m;
    m.guest = in.u16();
    m.address = in.text(0, kRelayAddressMax);
    return m;
  }
  case RelayType::kGuestClosed:
    return GuestClosed{in.u16()};
  case RelayType::kGuestFrame: {
    GuestFrame m;
    m.guest = in.u16();
    m.frame = in.blob(4 + static_cast<std::size_t>(limits::kHostFrame));
    if (!unframe(m.frame, limits::kHostFrame))
      return std::nullopt;
    return m;
  }
  }
  return std::nullopt;
}

} // namespace

RelayType typeOf(const RelayMessage &message) {
  // In the order of the variant.
  constexpr RelayType kTypes[] = {
      RelayType::kHost,
      RelayType::kJoin,
      RelayType::kReady,
      RelayType::kPing,
      RelayType::kPong,
      RelayType::kRefused,
      RelayType::kGuestOpened,
      RelayType::kGuestClosed,
      RelayType::kGuestFrame};
  static_assert(std::variant_size_v<RelayMessage> == sizeof(kTypes) / sizeof(kTypes[0]));
  return kTypes[message.index()];
}

Bytes encodeRelay(const RelayMessage &message) {
  Writer out;
  std::visit(Encode{out}, message);
  return out.take();
}

Bytes relayFrame(const RelayMessage &message) {
  return encodeFrame(static_cast<std::uint8_t>(typeOf(message)), encodeRelay(message));
}

std::optional<RelayMessage> decodeRelay(std::uint8_t type, const Bytes &content) {
  Reader in(content);
  std::optional<RelayMessage> message = read(type, in);
  if (!in.complete())
    return std::nullopt;
  return message;
}

std::optional<std::uint16_t> relayProtocolOf(const Bytes &content) {
  Reader in(content);
  if (!magic(in))
    return std::nullopt;
  const std::uint16_t protocol = in.u16();
  if (!in.ok())
    return std::nullopt;
  return protocol;
}

} // namespace eos::net
