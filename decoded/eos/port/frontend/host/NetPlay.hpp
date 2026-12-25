#pragma once

// The program's side of a network game (P17 3.7, 3.8): joins the sessions of net/, the sockets
// of net/socket/ and the screens (UiState). The host's own player is a client too, over a memory
// link, so it sees what everybody sees. No SDL.

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../../app/GameSession.hpp"
#include "../../net/ClientSession.hpp"
#include "../../net/HostSession.hpp"
#include "../../net/socket/LanList.hpp"
#include "../../net/socket/TcpLink.hpp"
#include "../../net/wire/MemoryLink.hpp"
#include "../UiState.hpp"

namespace eos::frontend::host {

struct NetPlayOptions {
  std::string folder; // UTF-8; network.cfg is kept there. Empty: nothing is kept.
  std::uint16_t port{net::kTcpPort}; // a host listens here; 0: any free port
  std::uint16_t lanPort{net::kLanPort}; // the list of games on the local network
  bool loopbackSearch{false}; // search on this machine only (checks)
};

class NetPlay {
public:
  explicit NetPlay(NetPlayOptions options);
  ~NetPlay();
  NetPlay(const NetPlay &) = delete;
  NetPlay &operator=(const NetPlay &) = delete;

  // Takes ui.netRequests, runs the links and sessions, fills ui.net and moves ui.screen. Call it
  // every frame.
  void poll(UiState &ui, std::uint64_t nowMs);

  // Hosts or joins: the screens' intents go to apply(), not to the offline session.
  [[nodiscard]] bool active() const noexcept {
    return client_ != nullptr;
  }
  // There is a network game to draw: game().
  [[nodiscard]] bool playing() const noexcept {
    return client_ && client_->hasTurn();
  }
  [[nodiscard]] bool hosting() const noexcept {
    return host_ != nullptr;
  }
  // The seat's copy of the game; an empty game when not playing.
  [[nodiscard]] const game::Game &game() const noexcept;

  // Commands, Next Quarter (it ends one's quarter), restart and leaving, with what follows for
  // the screens. SaveRequested is the caller's: it asks maySave() first.
  void apply(UiState &ui, const app::Intents &intents);

  // Only the host saves a network game. Says so in the status line otherwise.
  bool maySave(UiState &ui) const;
  // The host's game at the start of the quarter; empty for anybody else.
  [[nodiscard]] std::optional<state::SaveResult> save() const;

  // Before the program ends: takes what is left of ui.netRequests, leaves and gives the last
  // messages a moment to go out.
  void shutdown(UiState &ui);

  // Where a lobby of this object listens (checks); 0 without one.
  [[nodiscard]] std::uint16_t port() const noexcept {
    return listener_ ? listener_->port() : 0;
  }
  [[nodiscard]] std::uint16_t lanPort() const noexcept {
    return lan_host_ ? lan_host_->port() : 0;
  }

private:
  void take(UiState &ui, std::uint64_t nowMs);
  void openLobby(UiState &ui, const OpenLobby &request);
  void join(UiState &ui, const Join &request);
  void search(bool on);
  void tickSessions(std::uint64_t nowMs);
  // Drops the sessions and links and clears ui.net but for the form.
  void end(UiState &ui);
  // The connection is over: back to the Network screen with the reason.
  void lost(UiState &ui, std::string text);
  void follow(UiState &ui);
  void fill(UiState &ui) const;
  void advertise(std::uint64_t nowMs);
  void readSettings(NetView &net);
  void writeSettings(const NetView &net);

  struct Retired {
    std::unique_ptr<net::Link> link;
    std::uint64_t until{};
  };

  NetPlayOptions options_;
  // A host has all of these; a guest only connection_ and client_.
  std::unique_ptr<net::TcpListener> listener_;
  net::MemoryLink::Pair local_;
  std::unique_ptr<net::HostSession> host_;
  std::unique_ptr<net::LanHost> lan_host_;
  std::unique_ptr<net::TcpConnection> connection_;
  std::unique_ptr<net::ClientSession> client_;
  std::unique_ptr<net::LanSearch> search_;
  std::vector<Retired> retired_; // closed links that may still have data to send
  std::vector<std::string> reach_;
  std::string code_;
  game::Game before_; // the copy as last shown: what a new turn replaces
  game::Game empty_;
  bool settings_read_{false};
  std::uint64_t now_{};
};

} // namespace eos::frontend::host
