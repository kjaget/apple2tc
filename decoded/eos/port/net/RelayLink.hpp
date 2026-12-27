#pragma once

// The two links through a relay. Each is a Link made from an inner Link to the relay, so that the
// sessions work as over a direct connection. No sockets or clocks: what opens the inner link and
// the time are passed in.
//
// How to call them:
//  * Every tick, call setTime(now), then tick the session, which polls the link. Nothing happens
//    between polls: the link connects, answers and gives up only in poll().
//  * The opener is called for each attempt and returns a new inner link with a function for its
//    error text. The inner link must receive frames with n up to kRelayToHostFrame for a host and
//    up to limits::kHostFrame for a guest, for example
//      auto tcp = std::make_unique<TcpConnection>(address, kRelayToHostFrame);
//      auto *raw = tcp.get();
//      return RelayDial{std::move(tcp), [raw] { return raw->error(); }};
//    TcpConnection takes port 24642 when the address has none: the relay's default port is another,
//    so the caller writes it into the address.
//  * A host makes the link first, with an empty code, because the session takes it when it is
//    made and draws the code then: after that, link.setCode(session.code()). Then, after every
//    session.tick():
//      if (link.takeCodeInUse() && session.newCode())
//        link.setCode(session.code());
//    For the lobby: "Relay <name>: " followed by link.text().
//  * Before a link is destroyed: HostSession::close() or ClientSession::leave(), then stop() for a
//    host, and go on calling poll() for a moment so that the last messages go out.
//  * A guest makes a new RelayGuestLink for each new attempt. When the session says that the
//    connection closed, text() says what the relay or the way to it reported.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "wire/Link.hpp"
#include "wire/RelayMessages.hpp"

namespace eos::net {

inline constexpr std::uint64_t kRelayAnswerMs = 10000; // RelayReady arrives within this
inline constexpr std::uint64_t kRelayRetryMs = 5000;
inline constexpr unsigned kRelayNewCodes = 5; // for "This code is in use."

// Largest n of a frame from the relay to a host: a guest's largest frame and its wrapping.
inline constexpr std::uint32_t kRelayToHostFrame = limits::kClientFrame + 16;

// The texts of RelayRefused.
inline constexpr const char *kRelayWrongKey = "Wrong relay key.";
inline constexpr const char *kRelayNoGame = "No game with this code.";
inline constexpr const char *kRelayCodeInUse = "This code is in use.";
inline constexpr const char *kRelayFull = "The relay is full.";
inline constexpr const char *kRelayTooMany = "Too many attempts. Try again later.";
inline constexpr const char *kRelayOtherVersion = "This relay has another version.";

// One attempt to reach the relay.
struct RelayDial {
  std::unique_ptr<Link> link; // may be empty when none can be made
  std::function<std::string()> error; // its text for the player; may be empty
};
using OpenRelay = std::function<RelayDial()>;

// A host's link: each guest of the relay is a connection of its own. Its ConnIds are never used
// twice. When the way to the relay is lost every guest is reported closed, and the link tries
// again every 5 s, except after "Wrong relay key.".
class RelayHostLink final : public Link {
public:
  enum class State { kConnecting, kOpen, kLost, kCodeInUse, kWrongKey, kStopped };

  // With an empty code the link waits for setCode().
  RelayHostLink(OpenRelay open, std::string key, std::string code);

  void setTime(std::uint64_t nowMs) noexcept {
    now_ = nowMs;
  }
  void poll(std::vector<LinkEvent> &events) override;
  void send(ConnId id, const Bytes &frame) override;
  void close(ConnId id) override;

  [[nodiscard]] State state() const noexcept {
    return state_;
  }
  // For the lobby: "connecting", "open" or why it is not.
  [[nodiscard]] const std::string &text() const noexcept {
    return text_;
  }
  // True once after each "This code is in use.", until 5 new codes were set.
  [[nodiscard]] bool takeCodeInUse() noexcept;
  // The first code of an empty one, or another: the next poll opens the game under it.
  void setCode(const std::string &code);
  // Closes the way to the relay after what waits, for good. poll() sends the rest.
  void stop();

private:
  void open();
  void handle(const LinkEvent &event);
  void frame(const Bytes &whole);
  void refused(const std::string &text);
  // The connection is given up; the guests are closed and it is tried again later.
  void lose(State state, const std::string &text);
  void unreadable();
  void toRelay(const RelayMessage &message);

  OpenRelay open_;
  std::string key_;
  std::string code_;
  RelayDial dial_;
  std::optional<ConnId> connection_; // of the inner link
  State state_{State::kConnecting};
  std::string text_{"connecting"};
  std::map<std::uint16_t, ConnId> guests_; // by the relay's number
  std::map<ConnId, std::uint16_t> numbers_; // the same, the other way
  std::set<std::uint16_t> used_; // numbers of this connection
  std::vector<LinkEvent> pending_; // for the next poll
  std::uint64_t now_{};
  std::uint64_t started_{}; // of the attempt
  std::uint64_t retry_{}; // the next attempt
  std::uint64_t heard_{};
  std::uint64_t pinged_{};
  ConnId next_{1};
  unsigned new_codes_{};
  bool code_in_use_{}; // not yet taken
};

// A guest's link: one connection, opened when the relay has connected it to the host. After that
// the frames are the game's own. It does not try again: that is the owner's part.
class RelayGuestLink final : public Link {
public:
  enum class State { kConnecting, kOpen, kClosed };
  static constexpr ConnId kConnection = 1;

  RelayGuestLink(OpenRelay open, std::string code);

  void setTime(std::uint64_t nowMs) noexcept {
    now_ = nowMs;
  }
  void poll(std::vector<LinkEvent> &events) override;
  void send(ConnId id, const Bytes &frame) override;
  void close(ConnId id) override;

  [[nodiscard]] State state() const noexcept {
    return state_;
  }
  // "connecting", "open", or why the connection closed; empty after close().
  [[nodiscard]] const std::string &text() const noexcept {
    return text_;
  }

private:
  void handle(const LinkEvent &event, std::vector<LinkEvent> &events);
  void fail(const std::string &text, std::vector<LinkEvent> &events);
  [[nodiscard]] std::string errorOr(const char *text) const;

  OpenRelay open_;
  std::string code_;
  RelayDial dial_;
  std::optional<ConnId> connection_; // of the inner link
  State state_{State::kConnecting};
  std::string text_{"connecting"};
  std::string peer_;
  std::uint64_t now_{};
  std::uint64_t started_{};
  bool dialed_{};
};

} // namespace eos::net
