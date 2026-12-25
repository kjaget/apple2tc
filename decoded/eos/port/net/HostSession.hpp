#pragma once

// The host of a network game (P17 3.7). It holds the state at the start of the quarter and, for
// each seat, a copy that starts from that seat's view and takes the seat's moves. When every
// Human seat has ended, the moves are played on the start state in the order of the seats and the
// quarter is settled. No sockets, clocks or random devices: links, time and random bytes are
// passed in.

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../game/Controller.hpp"
#include "Session.hpp"
#include "wire/Limits.hpp"

namespace eos::net {

// Fills the buffer with random bytes.
using RandomBytes = std::function<void(std::uint8_t *, std::size_t)>;

class HostSession {
public:
  // The Human slots of `setup` are the seats. `hostLink` is the link of the host's own player,
  // who takes the first seat and is not held to the abuse limits; `others` are the ways in for
  // everybody else. The links outlive the session.
  HostSession(
      const game::SetupGame &setup,
      RandomBytes random,
      Link &hostLink,
      const std::vector<Link *> &others = {},
      BuildInfo build = thisBuild());

  // Polls the links, answers, and settles the quarter when the last seat ends it.
  void tick(std::uint64_t nowMs);

  // Starts the game from the lobby. False while a seat is open, or when the game refuses the
  // setup.
  [[nodiscard]] bool start();
  // The mission from its first quarter. False in the lobby.
  [[nodiscard]] bool restart();
  // Replaces the state at the start of the quarter and starts the turn again. False in the
  // lobby, or when the state does not load.
  [[nodiscard]] bool replaceStart(const state::Blob &start);

  [[nodiscard]] const std::string &code() const noexcept {
    return code_;
  }
  [[nodiscard]] const GameId &gameId() const noexcept {
    return game_id_;
  }
  [[nodiscard]] Roster roster() const;
  // The game at the start of the quarter.
  [[nodiscard]] const game::Game &game() const noexcept {
    return controller_.game();
  }
  // Moves of the settlement that the game refused. Always 0.
  [[nodiscard]] std::size_t refusedAtSettle() const noexcept {
    return refused_at_settle_;
  }
  // Ends of a quarter at which a client's copy differed from the host's. Always 0.
  [[nodiscard]] std::size_t differences() const noexcept {
    return differences_;
  }

private:
  using Key = std::pair<std::size_t, ConnId>; // link index, connection

  struct Connection {
    std::string peer;
    std::optional<std::size_t> seat; // empty until the Hello is accepted
    std::uint64_t opened{};
    std::uint64_t heard{};
    std::uint64_t pinged{};
    TokenBucket frames;
  };

  struct Seat {
    std::optional<Key> connection;
    bool taken{}; // somebody has this seat
    Token token{};
    std::string name;
    SeatProgress progress{SeatProgress::kPlaying};
    std::uint32_t epoch{};
    std::uint32_t lastNumber{};
    std::vector<Move> moves; // accepted, this quarter
    state::Blob view; // the start of the quarter as this seat sees it
    game::Controller copy; // the view with the moves played
  };

  struct WrongCodes {
    std::vector<std::uint64_t> times;
    std::uint64_t refusedUntil{};
  };

  [[nodiscard]] bool isHuman(std::size_t seat) const;
  [[nodiscard]] bool isHostLink(const Key &key) const noexcept {
    return key.first == 0;
  }
  void handle(const Key &key, const LinkEvent &event);
  void opened(const Key &key, const std::string &peer);
  void received(const Key &key, const Bytes &whole);
  void hello(const Key &key, const Bytes &content);
  void command(std::size_t seat, const Command &message);
  void endQuarter(std::size_t seat, const EndQuarter &message);
  void takeBack(std::size_t seat, const TakeBack &message);
  void checkTimes();
  void settle();
  // Makes the seat's view and copy of the current start state.
  void newQuarter(std::size_t seat);
  void newTurns(TurnWhy why);
  void sendTurn(std::size_t seat, TurnWhy why);
  void send(const Key &key, const Message &message);
  void broadcastRoster();
  // Sends Refused and closes.
  void refuse(const Key &key, const std::string &text);
  // Closes the connection and frees or marks its seat.
  void drop(const Key &key);
  // The connection is gone.
  void forget(const Key &key);

  game::SetupGame setup_;
  RandomBytes random_;
  BuildInfo build_;
  std::vector<Link *> links_; // the host player's first
  std::string code_;
  GameId game_id_{};
  std::map<Key, Connection> connections_;
  std::map<std::string, WrongCodes> wrong_codes_; // by address
  std::array<Seat, 4> seats_{};
  RosterPhase phase_{RosterPhase::kLobby};
  game::Controller controller_; // the start of the quarter
  state::Blob restart_; // the start of the mission
  std::uint64_t now_{};
  std::size_t refused_at_settle_{};
  std::size_t differences_{};
};

} // namespace eos::net
