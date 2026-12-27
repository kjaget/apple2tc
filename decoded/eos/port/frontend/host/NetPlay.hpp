#pragma once

// The program's side of a network game (P17 3.7, 3.8): joins the sessions of net/, the sockets
// of net/socket/ and the screens (UiState). The host's own player is a client too, over a memory
// link, so it sees what everybody sees. No SDL.

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "../../app/GameSession.hpp"
#include "../../net/ClientSession.hpp"
#include "../../net/HostSession.hpp"
#include "../../net/NetSave.hpp"
#include "../../net/RelayLink.hpp"
#include "../../net/socket/LanList.hpp"
#include "../../net/socket/TcpLink.hpp"
#include "../../net/wire/MemoryLink.hpp"
#include "../UiState.hpp"

namespace eos::frontend::host {

struct NetPlayOptions {
  // UTF-8; network.cfg, seats.cfg and the autosaves are kept there. Empty: nothing is kept.
  std::string folder;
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
  // There is a network game to draw: game(). Also while a lost connection is tried again.
  [[nodiscard]] bool playing() const noexcept {
    return client_ && (client_->hasTurn() || (retry_ && shown_));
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
  // The network save (P17 3.10) of the host's game; empty for anybody else.
  [[nodiscard]] std::optional<net::Bytes> save() const;

  // A file that was chosen to load. A network save, or any file chosen on the Network screen,
  // is for the network: it opens its lobby or says why not.
  enum class Opened { kNotNetwork, kLobby, kRefused };
  Opened openFile(UiState &ui, const net::Bytes &file);
  // True once after "Host a saved game": the caller asks for the file and calls openFile().
  [[nodiscard]] bool takeFileRequest() noexcept {
    return std::exchange(wants_file_, false);
  }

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
  // Where a guest joins, kept to try again.
  struct Dial {
    std::string address;
    std::string code;
    std::string name;
    bool relay{false}; // `address` is the relay's
  };
  // A line of seats.cfg.
  struct SeatEntry {
    net::GameId game{};
    net::Token token{};
    std::string code;
    std::string host; // of the address, without the port
  };
  struct Retry {
    std::uint64_t until{};
    std::uint64_t next{};
  };

  void take(UiState &ui, std::uint64_t nowMs);
  void openLobby(UiState &ui, const OpenLobby &request);
  void join(UiState &ui, const Join &request);
  // A new connection to dial_ with the token.
  void connect(const net::Token &token);
  void rejoin(UiState &ui);
  // Listens for a lobby; says why not on the Network screen.
  [[nodiscard]] bool listen(UiState &ui);
  // The links by which guests come in: the listener, and the relay when it is asked for.
  [[nodiscard]] std::vector<net::Link *> waysIn(const NetView &net);
  void lobbyOpened(UiState &ui, const std::string &name);
  void startGame(UiState &ui);
  // Autosaves and says goodbye, as host or guest, and ends.
  void leave(UiState &ui);
  void autosave(UiState &ui);
  // The connection closed: another token, another attempt, or lost().
  void closed(UiState &ui);
  void welcomed();
  // The tokens to try at a lobby, the likeliest first; one empty token when none fits.
  [[nodiscard]] std::vector<net::Token> tokensFor(const Dial &dial) const;
  [[nodiscard]] std::vector<SeatEntry> readSeats() const;
  void pollRetired(std::uint64_t nowMs);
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
    const net::TcpListener *listener{}; // `link`, when it is one
  };

  NetPlayOptions options_;
  // A host has all of these but the last two; a guest only client_ and one of those two.
  // relay_host_ is there only for a lobby that is open on a relay.
  std::unique_ptr<net::TcpListener> listener_;
  net::MemoryLink::Pair local_;
  std::unique_ptr<net::HostSession> host_;
  std::unique_ptr<net::LanHost> lan_host_;
  std::unique_ptr<net::RelayHostLink> relay_host_;
  std::unique_ptr<net::TcpConnection> connection_;
  std::unique_ptr<net::RelayGuestLink> relay_guest_;
  std::unique_ptr<net::ClientSession> client_;
  std::unique_ptr<net::LanSearch> search_;
  std::vector<Retired> retired_; // closed links that may still have data to send
  std::vector<std::string> reach_;
  std::string relay_name_; // of relay_host_, as it was typed
  std::string code_;
  game::Game before_; // the copy as last shown: what a new turn replaces
  game::Game empty_;
  Dial dial_;
  std::vector<net::Token> tokens_; // still to try
  net::Token token_{}; // of the guest's seat
  std::optional<Retry> retry_;
  bool welcomed_{false}; // this connection has a seat
  bool seated_{false}; // a connection to this game had a seat
  bool shown_{false}; // before_ holds a game
  bool rejoin_{false}; // the Network screen offers "Rejoin"
  bool saved_lobby_{false};
  bool wants_file_{false};
  std::uint16_t autosaved_quarter_{};
  bool settings_read_{false};
  std::uint64_t now_{};
};

} // namespace eos::frontend::host
