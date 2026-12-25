#include "NetPlay.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>
#include <thread>
#include <utility>
#include <variant>

#include "../../net/socket/Socket.hpp"
#include "../../state/State.hpp"

namespace eos::frontend::host {

namespace {

constexpr std::uint16_t kNoTimer = 0xFFFF;
constexpr std::uint64_t kRetireMs = 10000;
constexpr std::size_t kSettingsBytes = 4096; // network.cfg is not read beyond this
constexpr int kTimerChoices[] = {0, 2, 5, 10, 15, 30};
constexpr const char *kEndedText = "You have ended the quarter. Take it back to change something.";

void randomBytes(std::uint8_t *data, std::size_t size) {
  std::random_device device;
  for (std::size_t i = 0; i < size; ++i)
    data[i] = static_cast<std::uint8_t>(device() & 0xFFU);
}

// Printable ASCII, at most kNetAddressMax characters.
std::string cleanAddress(const std::string &text) {
  std::string out;
  for (const char c : text) {
    if (c > 0x20 && c <= 0x7E && out.size() < kNetAddressMax)
      out.push_back(c);
  }
  return out;
}

std::filesystem::path settingsPath(const std::string &folder) {
  return std::filesystem::u8path(folder) / "network.cfg";
}

// "On this network: <address>, port <n>" for each address of this machine.
std::vector<std::string> reachLines(std::uint16_t port) {
  const std::string tail = ", port " + std::to_string(port);
  std::vector<std::string> lines;
  net::sock::startup();
  for (const auto &entry : net::sock::ipv4Interfaces()) {
    if ((entry.address >> 24U) == 127U)
      continue;
    lines.push_back(
        "On this network: " + net::sock::hostText(net::sock::ipv4Address(entry.address, 0)) + tail);
  }
  if (lines.empty())
    lines.push_back("On this computer: 127.0.0.1" + tail);
  return lines;
}

NetPresence presenceOf(net::Presence presence) {
  switch (presence) {
  case net::Presence::kHere:
    return NetPresence::Here;
  case net::Presence::kAway:
    return NetPresence::Away;
  case net::Presence::kOpen:
    break;
  }
  return NetPresence::Open;
}

NetProgress progressOf(net::SeatProgress progress) {
  switch (progress) {
  case net::SeatProgress::kEnded:
    return NetProgress::Ended;
  case net::SeatProgress::kEndedByHost:
    return NetProgress::EndedByHost;
  case net::SeatProgress::kComputerStands:
    return NetProgress::ComputerStands;
  case net::SeatProgress::kPlaying:
    break;
  }
  return NetProgress::Playing;
}

TurnStartWhy whyOf(net::TurnWhy why) {
  switch (why) {
  case net::TurnWhy::kNewGame:
    return TurnStartWhy::NewGame;
  case net::TurnWhy::kNextQuarter:
    return TurnStartWhy::NextQuarter;
  case net::TurnWhy::kRestart:
    return TurnStartWhy::Restart;
  case net::TurnWhy::kCatchingUp:
    break;
  }
  return TurnStartWhy::CatchingUp;
}

} // namespace

NetPlay::NetPlay(NetPlayOptions options) : options_(std::move(options)) {}

NetPlay::~NetPlay() = default;

const game::Game &NetPlay::game() const noexcept {
  return client_ ? client_->game() : empty_;
}

void NetPlay::poll(UiState &ui, std::uint64_t nowMs) {
  now_ = nowMs;
  if (!settings_read_) {
    settings_read_ = true;
    readSettings(ui.net);
  }
  take(ui, nowMs);
  tickSessions(nowMs);
  if (client_)
    follow(ui);
  if (search_) {
    search_->poll(nowMs);
    ui.net.lanGames.clear();
    for (const net::LanGame &found : search_->games()) {
      NetLanGame entry;
      entry.name = found.info.name;
      entry.address = found.address;
      if (found.info.tcpPort != net::kTcpPort)
        entry.address += ":" + std::to_string(found.info.tcpPort);
      entry.mission = found.info.mission;
      entry.openSeats = found.info.openSeats;
      entry.running = found.info.phase != static_cast<std::uint8_t>(net::RosterPhase::kLobby);
      ui.net.lanGames.push_back(std::move(entry));
    }
  }
  fill(ui);
  advertise(nowMs);
  for (Retired &old : retired_) {
    std::vector<net::LinkEvent> ignored;
    old.link->poll(ignored);
  }
  retired_.erase(
      std::remove_if(
          retired_.begin(),
          retired_.end(),
          [nowMs](const Retired &old) { return nowMs >= old.until; }),
      retired_.end());
}

void NetPlay::take(UiState &ui, std::uint64_t nowMs) {
  std::vector<NetRequest> requests;
  requests.swap(ui.netRequests);
  for (const NetRequest &request : requests) {
    if (const auto *open = std::get_if<OpenLobby>(&request)) {
      openLobby(ui, *open);
    } else if (const auto *to = std::get_if<Join>(&request)) {
      join(ui, *to);
    } else if (const auto *on = std::get_if<Search>(&request)) {
      search(on->on);
      if (!on->on)
        ui.net.lanGames.clear();
    } else if (std::holds_alternative<Leave>(request)) {
      if (client_) {
        client_->leave();
        tickSessions(nowMs); // the host hears it
        end(ui);
      }
      ui.net.message.clear();
    } else if (std::holds_alternative<StartGame>(request)) {
      if (host_)
        ui.net.message = host_->start() ? "" : "The game cannot start: a seat is still open.";
    } else if (std::holds_alternative<eos::frontend::TakeBack>(request)) {
      if (client_ && client_->takeBack())
        ui.status.clear();
    } else if (std::holds_alternative<HostSaved>(request)) {
      ui.net.message = "Hosting a saved game is not possible yet.";
    } else {
      // EndFor, StandIn, WaitFor, Release and Rejoin: the sessions have no such calls yet.
      ui.net.message = "That is not possible yet.";
      ui.status = ui.net.message;
    }
  }
}

void NetPlay::search(bool on) {
  if (!on) {
    search_.reset();
    return;
  }
  if (search_)
    return;
  search_ = std::make_unique<net::LanSearch>(options_.lanPort, options_.loopbackSearch);
  if (!search_->ok())
    search_.reset();
}

void NetPlay::openLobby(UiState &ui, const OpenLobby &request) {
  if (client_)
    return;
  game::SetupGame setup = request.setup;
  std::size_t first = 0;
  while (first < setup.players.size() && setup.players[first].kind != game::PlayerKind::kHuman)
    ++first;
  if (first == setup.players.size()) {
    ui.net.message = "At least one player must be Human.";
    return;
  }
  // The first slot's name was offered as one's own, so a change there counts.
  std::string name = sanitizeName(first == 0 ? setup.players[0].name : ui.net.name);
  if (name.empty())
    name = "Host";

  auto listener = std::make_unique<net::TcpListener>(options_.port);
  if (!listener->ok()) {
    ui.net.message =
        "Cannot open a lobby on port " + std::to_string(options_.port) + ": " + listener->error();
    ui.screen = Screen::Network;
    return;
  }
  listener_ = std::move(listener);
  local_ = net::MemoryLink::pair();
  host_ = std::make_unique<net::HostSession>(
      setup, randomBytes, *local_.first, std::vector<net::Link *>{listener_.get()});
  code_ = host_->code();
  client_ = std::make_unique<net::ClientSession>(*local_.second, code_, name);
  reach_ = reachLines(listener_->port());
  lan_host_ = std::make_unique<net::LanHost>(options_.lanPort);
  if (!lan_host_->ok()) {
    lan_host_.reset();
    reach_.push_back("This game is not in the list of games: give the others the address.");
  }
  search(false);
  ui.net.lanGames.clear();
  ui.net.message = request.timerMinutes > 0 ? "The turn timer does not run yet." : "";
  ui.screen = Screen::Lobby;
  ui.modal = Modal::None;
  writeSettings(ui.net);
}

void NetPlay::join(UiState &ui, const Join &request) {
  if (client_)
    return;
  const std::string name = sanitizeName(ui.net.name);
  if (name.empty() || request.address.empty())
    return;
  ui.net.address = cleanAddress(request.address);
  code_ = sanitizeCode(request.code);
  connection_ = std::make_unique<net::TcpConnection>(request.address);
  client_ = std::make_unique<net::ClientSession>(*connection_, code_, name);
  search(false);
  ui.net.lanGames.clear();
  ui.net.message.clear();
  writeSettings(ui.net);
}

void NetPlay::tickSessions(std::uint64_t nowMs) {
  if (!client_)
    return;
  client_->tick(nowMs);
  if (host_) {
    host_->tick(nowMs);
    client_->tick(nowMs); // the host's player gets its answer at once
  }
}

void NetPlay::follow(UiState &ui) {
  if (client_->status() == net::ClientSession::Status::kClosed) {
    std::string text = client_->closedText();
    if (!client_->hasTurn() && connection_ && !connection_->error().empty())
      text = connection_->error();
    lost(ui, std::move(text));
    return;
  }
  const auto &roster = client_->roster();
  if (const auto why = client_->takeTurnStart()) {
    ui.net.seat = static_cast<std::uint8_t>(client_->seat());
    ui.net.phase = NetPhase::Playing;
    // What the status line said before the game does not belong to it.
    if (ui.screen != Screen::Gameplay)
      ui.status.clear();
    afterTurnStart(ui, whyOf(*why), before_, client_->game());
    before_ = client_->game();
  } else if (!client_->hasTurn() && roster && ui.screen == Screen::Network) {
    ui.screen = Screen::Lobby;
  }
  if (const auto refusal = client_->takeRefusal())
    ui.status = *refusal;
}

void NetPlay::fill(UiState &ui) const {
  NetView &view = ui.net;
  if (!client_) {
    view.phase = NetPhase::Off;
    return;
  }
  const auto &roster = client_->roster();
  view.host = host_ != nullptr;
  view.code = code_;
  view.reach = reach_;
  view.phase = client_->hasTurn() ? NetPhase::Playing : NetPhase::Connecting;
  if (!roster)
    return;
  if (!client_->hasTurn())
    view.phase = NetPhase::Lobby;
  view.seat = static_cast<std::uint8_t>(client_->seat());
  for (std::size_t s = 0; s < view.seats.size(); ++s) {
    const net::SeatInfo &from = roster->seats[s];
    view.seats[s] = {from.kind, from.name, presenceOf(from.presence), progressOf(from.progress)};
  }
  view.ended = client_->ended();
  view.standIn = view.seats[view.seat].progress == NetProgress::ComputerStands;
  view.secondsLeft = roster->secondsLeft == kNoTimer ? -1 : roster->secondsLeft;
}

void NetPlay::advertise(std::uint64_t nowMs) {
  if (!lan_host_ || !client_)
    return;
  const net::Roster roster = host_->roster();
  net::LanInfo info;
  info.protocol = net::kProtocol;
  info.fingerprint = net::thisBuild().fingerprint;
  info.tcpPort = listener_->port();
  info.mission = roster.mission;
  info.phase = static_cast<std::uint8_t>(roster.phase);
  for (const net::SeatInfo &seat : roster.seats) {
    if (seat.kind == game::PlayerKind::kHuman && seat.presence == net::Presence::kOpen)
      ++info.openSeats;
  }
  info.name = roster.seats[client_->seat()].name;
  lan_host_->setInfo(info);
  lan_host_->poll(nowMs);
}

void NetPlay::end(UiState &ui) {
  client_.reset();
  host_.reset(); // before the links it uses
  lan_host_.reset();
  listener_.reset();
  local_ = {};
  if (connection_) {
    connection_->close(net::TcpConnection::kConnection); // also one that is still connecting
    retired_.push_back({std::move(connection_), now_ + kRetireMs});
  }
  reach_.clear();
  code_.clear();
  before_ = {};

  NetView fresh;
  fresh.name = ui.net.name;
  fresh.address = ui.net.address;
  fresh.joinCode = ui.net.joinCode;
  fresh.timerMinutes = ui.net.timerMinutes;
  fresh.message = ui.net.message;
  ui.net = std::move(fresh);
}

void NetPlay::lost(UiState &ui, std::string text) {
  const bool away = ui.screen == Screen::Gameplay || ui.screen == Screen::Lobby;
  end(ui);
  ui.net.message = std::move(text);
  if (away) {
    ui.modal = Modal::None;
    ui.modalBeforeQuit = Modal::None;
    ui.quitAfterLeave = false;
    ui.status.clear();
    ui.screen = Screen::Network;
  }
  search(ui.screen == Screen::Network);
}

void NetPlay::apply(UiState &ui, const app::Intents &intents) {
  if (!client_)
    return;
  std::vector<app::Outcome> outcomes;
  for (const app::Intent &intent : intents.list) {
    if (const auto *command = std::get_if<game::Command>(&intent)) {
      if (client_->ended()) {
        outcomes.push_back({false, kEndedText, app::IntentKind::kCommand});
      } else if (std::holds_alternative<game::NextQuarter>(*command)) {
        if (client_->endQuarter())
          ui.status.clear();
      } else {
        outcomes.push_back(client_->apply(*command));
      }
    } else if (std::holds_alternative<app::RestartMission>(intent)) {
      if (!host_)
        ui.status = "Only the host can restart the mission.";
      else if (!host_->restart())
        ui.status = "The mission could not be restarted.";
    } else if (std::holds_alternative<app::BackToTitle>(intent)) {
      confirmLeave(ui, false);
    } else if (std::holds_alternative<app::Quit>(intent)) {
      confirmLeave(ui, true);
    } else if (std::holds_alternative<app::LoadRequested>(intent)) {
      ui.status = "A game cannot be loaded during a network game.";
    }
  }
  afterOutcomes(ui, outcomes, client_->game());
  before_ = client_->game();
}

bool NetPlay::maySave(UiState &ui) const {
  if (!client_ || (host_ && client_->hasTurn()))
    return true;
  ui.status = "Only the host can save the game.";
  return false;
}

std::optional<state::SaveResult> NetPlay::save() const {
  if (!host_ || !playing())
    return std::nullopt;
  return state::save(host_->game().state());
}

void NetPlay::shutdown(UiState &ui) {
  take(ui, now_);
  if (client_) {
    client_->leave();
    tickSessions(now_);
    end(ui);
  }
  // A moment for the Leave to go out.
  for (int i = 0; i < 20 && !retired_.empty(); ++i) {
    for (Retired &old : retired_) {
      std::vector<net::LinkEvent> ignored;
      old.link->poll(ignored);
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
  retired_.clear();
}

void NetPlay::readSettings(NetView &view) {
  if (options_.folder.empty())
    return;
  std::ifstream file(settingsPath(options_.folder), std::ios::binary);
  if (!file)
    return;
  std::string text(kSettingsBytes, '\0');
  file.read(&text[0], static_cast<std::streamsize>(text.size()));
  text.resize(static_cast<std::size_t>(file.gcount()));
  for (std::size_t at = 0; at < text.size();) {
    std::size_t next = text.find('\n', at);
    if (next == std::string::npos)
      next = text.size();
    std::string line = text.substr(at, next - at);
    at = next + 1;
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    const std::size_t equals = line.find('=');
    if (equals == std::string::npos)
      continue;
    const std::string key = line.substr(0, equals);
    const std::string value = line.substr(equals + 1);
    if (key == "name") {
      view.name = sanitizeName(value);
    } else if (key == "address") {
      view.address = cleanAddress(value);
    } else if (key == "timer") {
      for (const int minutes : kTimerChoices) {
        if (value == std::to_string(minutes))
          view.timerMinutes = minutes;
      }
    }
  }
}

void NetPlay::writeSettings(const NetView &view) {
  if (options_.folder.empty())
    return;
  // A file that cannot be written only means that the fields start empty next time.
  std::ofstream file(settingsPath(options_.folder), std::ios::binary | std::ios::trunc);
  file << "name=" << sanitizeName(view.name) << "\naddress=" << cleanAddress(view.address)
       << "\ntimer=" << view.timerMinutes << "\n";
}

} // namespace eos::frontend::host
