#pragma once

// A client of a network game (P17 3.7). It has the seat's copy of the game, plays each command
// there at once and sends the accepted ones.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "../app/GameSession.hpp"
#include "Session.hpp"

namespace eos::net {

class ClientSession {
public:
  enum class Status { kJoining, kJoined, kClosed };

  // `link` has one connection and outlives the session.
  ClientSession(
      Link &link,
      std::string code,
      std::string name,
      BuildInfo build = thisBuild(),
      Token token = {});

  void tick(std::uint64_t nowMs);

  // Plays the command on the copy and sends it when the game accepts it.
  app::Outcome apply(const game::Command &command);
  // False when there is no quarter to end, or it has ended.
  bool endQuarter();
  // False when the quarter has not ended.
  bool takeBack();
  void leave();

  [[nodiscard]] Status status() const noexcept {
    return status_;
  }
  // Why the connection closed: the host's text when it refused or said goodbye.
  [[nodiscard]] const std::string &closedText() const noexcept {
    return closed_text_;
  }
  // Valid once joined.
  [[nodiscard]] std::size_t seat() const noexcept {
    return seat_;
  }
  [[nodiscard]] const Token &token() const noexcept {
    return token_;
  }
  [[nodiscard]] const GameId &gameId() const noexcept {
    return game_id_;
  }
  [[nodiscard]] const std::optional<Roster> &roster() const noexcept {
    return roster_;
  }
  // A TurnStart has arrived, so there is a copy.
  [[nodiscard]] bool hasTurn() const noexcept {
    return has_turn_;
  }
  // The `why` of a TurnStart that arrived since the last call.
  [[nodiscard]] std::optional<TurnWhy> takeTurnStart();
  // The text of a MoveRefused that arrived since the last call.
  [[nodiscard]] std::optional<std::string> takeRefusal();
  [[nodiscard]] bool ended() const noexcept {
    return ended_;
  }
  // The seat's copy of the game.
  [[nodiscard]] const game::Game &game() const noexcept {
    return copy_.game();
  }
  // The same copy, to change it behind the session's back (checks).
  [[nodiscard]] app::GameSession &copy() noexcept {
    return copy_;
  }

private:
  void received(const Bytes &whole);
  void startTurn(const TurnStart &turn);
  void send(const Message &message);
  void close(const std::string &text);

  Link &link_;
  std::string code_;
  std::string name_;
  BuildInfo build_;
  Token token_;
  GameId game_id_{};
  std::optional<ConnId> connection_;
  Status status_{Status::kJoining};
  std::string closed_text_;
  std::size_t seat_{};
  std::optional<Roster> roster_;
  app::GameSession copy_;
  bool has_turn_{};
  bool ended_{};
  std::uint32_t epoch_{};
  std::uint32_t number_{}; // of the last command sent in this epoch
  std::uint32_t moves_{}; // accepted in this quarter
  std::optional<TurnWhy> new_turn_;
  std::optional<std::string> refusal_;
  std::uint64_t now_{};
  std::uint64_t heard_{};
  std::uint64_t pinged_{};
};

} // namespace eos::net
