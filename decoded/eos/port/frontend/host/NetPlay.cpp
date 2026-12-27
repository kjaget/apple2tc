#include "NetPlay.hpp"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <random>
#include <system_error>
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
constexpr const char *kRetryText = "Connection lost. Trying again.";
constexpr const char *kNotNowText = "That is not possible now.";
// What ClientSession says of a connection that was lost without a text from the host, and what
// HostSession says when it has no seat for the token.
constexpr const char *kLostText = "The connection to the host is lost.";
constexpr const char *kSilentText = "The host does not answer.";
constexpr const char *kFullText = "No open seat.";
constexpr const char *kFullHelpText =
    "No open seat. To come back to your own, use the name you had in the game. Or the host "
    "releases a seat under Players.";
constexpr const char *kHostLeftText = "The host has ended the game.";
constexpr std::uint64_t kRetryEveryMs = 5000;
// Through a relay every attempt while the host is away counts as a wrong code there.
constexpr std::uint64_t kRelayRetryEveryMs = 10000;
constexpr std::uint16_t kRelayPort = 24643;
constexpr std::uint64_t kRetryForMs = 120000;
constexpr std::uint64_t kByeMs = 2000; // a leaving host waits this long for its Bye to go out
constexpr std::size_t kSeatsKept = 20;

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

// A key is printable ASCII without spaces.
std::string cleanKey(const std::string &text) {
  std::string out;
  for (const char c : text) {
    if (c > 0x20 && c <= 0x7E && out.size() < kNetKeyMax)
      out.push_back(c);
  }
  return out;
}

// Opens a connection to the relay `name` for one of the relay links.
net::OpenRelay relayDialer(const std::string &name, std::uint32_t receiveLimit) {
  return [name, receiveLimit]() -> net::RelayDial {
    const auto target = net::parseTarget(name, kRelayPort);
    if (!target)
      return {nullptr, [] { return std::string("That is not a relay's name."); }};
    // TcpConnection has another default port, so the port is written into the address.
    const bool six = target->host.find(':') != std::string::npos;
    const std::string address =
        (six ? "[" + target->host + "]" : target->host) + ":" + std::to_string(target->port);
    auto tcp = std::make_unique<net::TcpConnection>(address, receiveLimit);
    auto *raw = tcp.get();
    return {std::move(tcp), [raw] { return raw->error(); }};
  };
}

std::uint64_t retryEvery(bool relay) {
  return relay ? kRelayRetryEveryMs : kRetryEveryMs;
}

std::filesystem::path settingsPath(const std::string &folder) {
  return std::filesystem::u8path(folder) / "network.cfg";
}

std::string hexOf(const std::uint8_t *data, std::size_t size) {
  constexpr char kHex[] = "0123456789abcdef";
  std::string out;
  for (std::size_t i = 0; i < size; ++i) {
    out.push_back(kHex[data[i] >> 4U]);
    out.push_back(kHex[data[i] & 0x0FU]);
  }
  return out;
}

// Exactly 2 * size hex digits.
bool fromHex(const std::string &text, std::uint8_t *data, std::size_t size) {
  if (text.size() != 2 * size)
    return false;
  for (std::size_t i = 0; i < text.size(); ++i) {
    const char c = text[i];
    int value = 0;
    if (c >= '0' && c <= '9')
      value = c - '0';
    else if (c >= 'a' && c <= 'f')
      value = c - 'a' + 10;
    else
      return false;
    data[i / 2] = static_cast<std::uint8_t>((i % 2 == 0 ? 0 : data[i / 2] << 4) | value);
  }
  return true;
}

// The machine of an address, without the port and in small letters.
std::string hostOf(const std::string &address) {
  const auto target = net::parseTarget(address);
  std::string host = target ? target->host : std::string();
  for (char &c : host)
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return host;
}

// Writes to a temporary name and renames it, so that the file is always whole.
bool writeWhole(const std::filesystem::path &path, const char *data, std::size_t size) {
  std::filesystem::path temporary = path;
  temporary += ".tmp";
  std::ofstream file(temporary, std::ios::binary | std::ios::trunc);
  file.write(data, static_cast<std::streamsize>(size));
  file.close();
  std::error_code error;
  if (file)
    std::filesystem::rename(temporary, path, error);
  const bool good = file && !error;
  if (!good)
    std::filesystem::remove(temporary, error);
  return good;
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
  if (client_ && client_->hasTurn())
    return client_->game();
  return retry_ && shown_ ? before_ : empty_;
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
      entry.update = found.info.protocol > net::kProtocol ? NetLanGame::Update::Ours
          : found.info.protocol < net::kProtocol          ? NetLanGame::Update::Theirs
                                                          : NetLanGame::Update::None;
      ui.net.lanGames.push_back(std::move(entry));
    }
  }
  fill(ui);
  advertise(nowMs);
  pollRetired(nowMs);
}

void NetPlay::pollRetired(std::uint64_t nowMs) {
  for (Retired &old : retired_) {
    std::vector<net::LinkEvent> ignored;
    old.link->poll(ignored);
  }
  retired_.erase(
      std::remove_if(
          retired_.begin(),
          retired_.end(),
          [nowMs](const Retired &old) {
            return nowMs >= old.until || (old.listener && old.listener->streams() == 0);
          }),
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
      ui.net.message.clear();
      leave(ui);
      rejoin_ = false;
    } else if (std::holds_alternative<StartGame>(request)) {
      startGame(ui);
    } else if (std::holds_alternative<eos::frontend::TakeBack>(request)) {
      if (client_ && client_->takeBack())
        ui.status.clear();
    } else if (std::holds_alternative<HostSaved>(request)) {
      wants_file_ = !client_;
    } else if (std::holds_alternative<Rejoin>(request)) {
      rejoin(ui);
    } else if (const auto *ended = std::get_if<EndFor>(&request)) {
      if (host_ && !host_->endFor(ended->seat))
        ui.status = kNotNowText;
    } else if (const auto *computer = std::get_if<StandIn>(&request)) {
      if (host_ && !host_->standIn(computer->seat))
        ui.status = kNotNowText;
    } else if (const auto *wait = std::get_if<WaitFor>(&request)) {
      if (host_ && !host_->waitFor(wait->seat))
        ui.status = kNotNowText;
    } else if (const auto *release = std::get_if<Release>(&request)) {
      if (host_ && !host_->release(release->seat))
        ui.status = kNotNowText;
    }
  }
}

void NetPlay::startGame(UiState &ui) {
  if (!host_)
    return;
  // A saved game that settles as it starts is saved; a new game at its first quarter is not.
  const auto quarter = host_->game().state().quarter;
  if (!host_->start()) {
    ui.net.message = "The game cannot start: a seat is still open.";
    return;
  }
  ui.net.message.clear();
  autosaved_quarter_ = saved_lobby_ ? quarter : host_->game().state().quarter;
}

void NetPlay::leave(UiState &ui) {
  if (!client_)
    return;
  if (host_) {
    if (client_->hasTurn())
      autosave(ui);
    host_->close(kHostLeftText);
  } else {
    client_->leave();
    tickSessions(now_); // the host hears it
  }
  end(ui);
}

void NetPlay::autosave(UiState &ui) {
  autosaved_quarter_ = host_->game().state().quarter;
  const auto save = host_->save();
  bool good = false;
  std::string name = "network-" + hexOf(host_->gameId().data(), host_->gameId().size()) + ".eos";
  if (save && !options_.folder.empty()) {
    const net::Bytes bytes = net::writeNetSave(*save);
    const auto path = std::filesystem::u8path(options_.folder) / name;
    name = path.u8string();
    good = writeWhole(path, reinterpret_cast<const char *>(bytes.data()), bytes.size());
  }
  if (!good) {
    ui.status = "Autosave failed: cannot write " + name;
    ui.net.message = ui.status;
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

  if (!listen(ui))
    return;
  host_ = std::make_unique<net::HostSession>(setup, randomBytes, *local_.first, waysIn(ui.net));
  int timer = 0;
  for (const int minutes : kTimerChoices) {
    if (request.timerMinutes == minutes)
      timer = minutes;
  }
  host_->setTimer(static_cast<std::uint8_t>(timer));
  saved_lobby_ = false;
  lobbyOpened(ui, name);
  writeSettings(ui.net);
}

NetPlay::Opened NetPlay::openFile(UiState &ui, const net::Bytes &file) {
  const bool marked = file.size() >= net::kMagic.size() &&
      std::equal(net::kMagic.begin(), net::kMagic.end(), file.begin());
  if (!marked && ui.screen != Screen::Network)
    return Opened::kNotNetwork;
  if (client_)
    return Opened::kRefused;
  const auto save = marked ? net::readNetSave(file) : std::nullopt;
  if (!save) {
    ui.net.message =
        marked ? "That saved network game cannot be read." : "That is not a saved network game.";
    ui.status = ui.net.message;
    return Opened::kRefused;
  }
  if (!listen(ui)) {
    ui.status = ui.net.message;
    return Opened::kRefused;
  }
  host_ = std::make_unique<net::HostSession>(*save, randomBytes, *local_.first, waysIn(ui.net));
  saved_lobby_ = true;
  const std::string name = sanitizeName(ui.net.name);
  ui.status.clear();
  lobbyOpened(ui, name.empty() ? "Host" : name);
  writeSettings(ui.net);
  return Opened::kLobby;
}

bool NetPlay::listen(UiState &ui) {
  // A game that was just left may still hold the port; its goodbye has gone out.
  retired_.erase(
      std::remove_if(
          retired_.begin(),
          retired_.end(),
          [](const Retired &old) { return old.listener != nullptr; }),
      retired_.end());
  auto listener = std::make_unique<net::TcpListener>(options_.port);
  if (!listener->ok()) {
    ui.net.message =
        "Cannot open a lobby on port " + std::to_string(options_.port) + ": " + listener->error();
    ui.screen = Screen::Network;
    return false;
  }
  listener_ = std::move(listener);
  local_ = net::MemoryLink::pair();
  return true;
}

std::vector<net::Link *> NetPlay::waysIn(const NetView &view) {
  std::vector<net::Link *> links{listener_.get()};
  relay_name_ = cleanAddress(view.relay);
  if (view.viaRelay && !relay_name_.empty()) {
    // The code follows when the session has drawn it.
    relay_host_ = std::make_unique<net::RelayHostLink>(
        relayDialer(relay_name_, net::kRelayToHostFrame), cleanKey(view.relayKey), std::string());
    links.push_back(relay_host_.get());
  }
  return links;
}

void NetPlay::lobbyOpened(UiState &ui, const std::string &name) {
  code_ = host_->code();
  if (relay_host_)
    relay_host_->setCode(code_);
  client_ = std::make_unique<net::ClientSession>(*local_.second, code_, name);
  reach_ = reachLines(listener_->port());
  if (ui.net.viaRelay && !relay_host_)
    reach_.push_back("Relay: none is named, so this game is not on one.");
  lan_host_ = std::make_unique<net::LanHost>(options_.lanPort);
  if (!lan_host_->ok()) {
    lan_host_.reset();
    reach_.push_back("This game is not in the list of games: give the others the address.");
  }
  search(false);
  rejoin_ = false;
  ui.net.lanGames.clear();
  ui.net.message.clear();
  ui.screen = Screen::Lobby;
  ui.modal = Modal::None;
}

void NetPlay::join(UiState &ui, const Join &request) {
  if (client_)
    return;
  const std::string name = sanitizeName(ui.net.name);
  if (name.empty() || request.address.empty())
    return;
  const std::string address = cleanAddress(request.address);
  (request.relay ? ui.net.relay : ui.net.address) = address;
  code_ = sanitizeCode(request.code);
  dial_ = {address, code_, name, request.relay};
  tokens_ = tokensFor(dial_);
  const net::Token first = tokens_.front();
  tokens_.erase(tokens_.begin());
  rejoin_ = false;
  connect(first);
  search(false);
  ui.net.lanGames.clear();
  ui.net.message.clear();
  writeSettings(ui.net);
}

void NetPlay::connect(const net::Token &token) {
  if (client_ && client_->hasTurn())
    before_ = client_->game();
  client_.reset(); // before the link it uses
  if (connection_) {
    connection_->close(net::TcpConnection::kConnection);
    retired_.push_back({std::move(connection_), now_ + kRetireMs});
  }
  if (relay_guest_) {
    relay_guest_->close(net::RelayGuestLink::kConnection);
    retired_.push_back({std::move(relay_guest_), now_ + kRetireMs});
  }
  welcomed_ = false;
  net::Link *link = nullptr;
  if (dial_.relay) {
    relay_guest_ = std::make_unique<net::RelayGuestLink>(
        relayDialer(dial_.address, net::limits::kHostFrame), dial_.code);
    relay_guest_->setTime(now_);
    link = relay_guest_.get();
  } else {
    connection_ = std::make_unique<net::TcpConnection>(dial_.address);
    link = connection_.get();
  }
  client_ =
      std::make_unique<net::ClientSession>(*link, dial_.code, dial_.name, net::thisBuild(), token);
}

void NetPlay::rejoin(UiState &ui) {
  if (client_ || !rejoin_)
    return;
  code_ = dial_.code;
  tokens_.clear();
  connect(token_);
  search(false);
  ui.net.lanGames.clear();
  ui.net.message.clear();
}

std::vector<net::Token> NetPlay::tokensFor(const Dial &dial) const {
  const auto entries = readSeats();
  // Behind a relay the machine of the host is not known: only the code tells which game it is.
  const std::string host = dial.relay ? std::string() : hostOf(dial.address);
  std::vector<net::Token> tokens;
  // The same lobby first, then what this machine has hosted before, newest first: a saved game
  // has a new code.
  for (const SeatEntry &entry : entries) {
    if (entry.code == dial.code)
      tokens.push_back(entry.token);
  }
  for (const SeatEntry &entry : entries) {
    if (entry.code != dial.code && !host.empty() && entry.host == host)
      tokens.push_back(entry.token);
  }
  if (tokens.empty())
    tokens.push_back(net::Token{});
  return tokens;
}

std::vector<NetPlay::SeatEntry> NetPlay::readSeats() const {
  std::vector<SeatEntry> entries;
  if (options_.folder.empty())
    return entries;
  std::ifstream file(std::filesystem::u8path(options_.folder) / "seats.cfg", std::ios::binary);
  if (!file)
    return entries;
  std::string text(kSettingsBytes, '\0');
  file.read(&text[0], static_cast<std::streamsize>(text.size()));
  text.resize(static_cast<std::size_t>(file.gcount()));
  // One entry per line: game id, token, code, host.
  for (std::size_t at = 0; at < text.size() && entries.size() < kSeatsKept;) {
    std::size_t next = text.find('\n', at);
    if (next == std::string::npos)
      next = text.size();
    std::string line = text.substr(at, next - at);
    at = next + 1;
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    std::string fields[4];
    std::size_t from = 0;
    for (std::string &field : fields) {
      const std::size_t space = std::min(line.find(' ', from), line.size());
      field = line.substr(std::min(from, line.size()), space - std::min(from, line.size()));
      from = space + 1;
    }
    SeatEntry entry;
    if (!fromHex(fields[0], entry.game.data(), entry.game.size()) ||
        !fromHex(fields[1], entry.token.data(), entry.token.size()))
      continue;
    entry.code = sanitizeCode(fields[2]);
    entry.host = cleanAddress(fields[3]);
    entries.push_back(std::move(entry));
  }
  return entries;
}

void NetPlay::welcomed() {
  welcomed_ = true;
  tokens_.clear();
  if (host_)
    return;
  token_ = client_->token();
  if (options_.folder.empty())
    return;
  auto entries = readSeats();
  const net::GameId game = client_->gameId();
  entries.erase(
      std::remove_if(
          entries.begin(),
          entries.end(),
          [&game](const SeatEntry &entry) { return entry.game == game; }),
      entries.end());
  const std::string host = dial_.relay ? std::string() : hostOf(dial_.address);
  entries.insert(entries.begin(), {game, token_, dial_.code, host});
  if (entries.size() > kSeatsKept)
    entries.resize(kSeatsKept);
  std::string text;
  for (const SeatEntry &entry : entries) {
    text += hexOf(entry.game.data(), entry.game.size()) + " " +
        hexOf(entry.token.data(), entry.token.size()) + " " + entry.code + " " + entry.host + "\n";
  }
  // A file that cannot be written only means that the seat is not found after a restart.
  writeWhole(std::filesystem::u8path(options_.folder) / "seats.cfg", text.data(), text.size());
}

void NetPlay::tickSessions(std::uint64_t nowMs) {
  if (!client_)
    return;
  if (relay_host_)
    relay_host_->setTime(nowMs);
  if (relay_guest_)
    relay_guest_->setTime(nowMs);
  // The host first: after a long stall its Ping reaches its own player before that one looks
  // at the clock. Twice, so that the host's player gets its answer at once.
  for (int i = 0; host_ && i < 2; ++i) {
    host_->tick(nowMs);
    client_->tick(nowMs);
  }
  if (!host_)
    client_->tick(nowMs);
  // Another host of the relay has this code: the lobby gets a new one, if nobody has joined.
  if (relay_host_ && relay_host_->takeCodeInUse() && host_->newCode()) {
    code_ = host_->code();
    relay_host_->setCode(code_);
  }
}

void NetPlay::closed(UiState &ui) {
  std::string text = client_->closedText();
  const bool silent = text == kLostText || text == kSilentText;
  if (!welcomed_ && text == kFullText && !tokens_.empty()) {
    const net::Token next = tokens_.front();
    tokens_.erase(tokens_.begin());
    connect(next);
    return;
  }
  if (!host_ && silent && (retry_ || seated_)) {
    if (!retry_) {
      retry_ = Retry{now_ + kRetryForMs, now_ + retryEvery(dial_.relay)};
      ui.status = kRetryText;
    }
    return;
  }
  if (!welcomed_ && text == kFullText)
    text = kFullHelpText;
  if (!client_->hasTurn() && connection_ && !connection_->error().empty())
    text = connection_->error();
  // What the relay or the way to it said, such as that no game has this code.
  if (!client_->hasTurn() && silent && relay_guest_ && !relay_guest_->text().empty() &&
      relay_guest_->state() == net::RelayGuestLink::State::kClosed)
    text = relay_guest_->text();
  if (host_ && client_->hasTurn())
    autosave(ui);
  // "Rejoin" stays while the host cannot be reached.
  const bool again = rejoin_ && silent;
  lost(ui, std::move(text));
  rejoin_ = again;
}

void NetPlay::follow(UiState &ui) {
  if (retry_ && now_ >= retry_->until) {
    lost(ui, kLostText);
    rejoin_ = true;
    return;
  }
  if (client_->status() == net::ClientSession::Status::kClosed) {
    closed(ui); // may have ended the game: then there is no client_
    if (retry_ && client_->status() == net::ClientSession::Status::kClosed &&
        now_ >= retry_->next) {
      retry_->next = now_ + retryEvery(dial_.relay);
      connect(token_);
    }
    if (retry_) {
      ui.status = kRetryText;
      ui.net.message = kRetryText;
    }
    return;
  }
  if (client_->status() == net::ClientSession::Status::kJoined && !welcomed_)
    welcomed();
  const auto &roster = client_->roster();
  if (roster)
    seated_ = true;
  if (retry_) {
    // Back once there is something to show again.
    if (!client_->hasTurn() && !(roster && roster->phase == net::RosterPhase::kLobby))
      return;
    retry_.reset();
    ui.status.clear();
    ui.net.message.clear();
  }
  if (roster)
    rejoin_ = false;
  if (const auto why = client_->takeTurnStart()) {
    ui.net.seat = static_cast<std::uint8_t>(client_->seat());
    ui.net.phase = NetPhase::Playing;
    // What the status line said before the game does not belong to it.
    if (ui.screen != Screen::Gameplay)
      ui.status.clear();
    afterTurnStart(ui, whyOf(*why), before_, client_->game());
    before_ = client_->game();
    shown_ = true;
  } else if (!client_->hasTurn() && roster && ui.screen == Screen::Network) {
    ui.screen = Screen::Lobby;
  }
  if (const auto refusal = client_->takeRefusal())
    ui.status = *refusal;
  if (host_ && client_->hasTurn() && host_->game().state().quarter != autosaved_quarter_)
    autosave(ui);
}

void NetPlay::fill(UiState &ui) const {
  NetView &view = ui.net;
  if (!client_) {
    view.phase = NetPhase::Off;
    view.canRejoin = rejoin_;
    return;
  }
  if (retry_)
    return; // the screens stay as they were
  view.saved = host_ && saved_lobby_;
  const auto &roster = client_->roster();
  view.host = host_ != nullptr;
  view.code = code_;
  view.reach = reach_;
  if (relay_host_)
    view.reach.push_back("Relay " + relay_name_ + ": " + relay_host_->text());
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
  if (relay_host_) {
    relay_host_->stop(); // after the goodbye, which is waiting
    retired_.push_back({std::move(relay_host_), now_ + kByeMs});
  }
  if (relay_guest_) {
    relay_guest_->close(net::RelayGuestLink::kConnection);
    retired_.push_back({std::move(relay_guest_), now_ + kRetireMs});
  }
  if (listener_) {
    // Polled until the goodbye is out.
    const net::TcpListener *listener = listener_.get();
    retired_.push_back({std::move(listener_), now_ + kByeMs, listener});
  }
  local_ = {};
  if (connection_) {
    connection_->close(net::TcpConnection::kConnection); // also one that is still connecting
    retired_.push_back({std::move(connection_), now_ + kRetireMs});
  }
  reach_.clear();
  code_.clear();
  before_ = {};
  tokens_.clear();
  retry_.reset();
  welcomed_ = false;
  seated_ = false;
  shown_ = false;
  saved_lobby_ = false;

  NetView fresh;
  fresh.name = ui.net.name;
  fresh.address = ui.net.address;
  fresh.joinCode = ui.net.joinCode;
  fresh.timerMinutes = ui.net.timerMinutes;
  fresh.message = ui.net.message;
  fresh.relay = ui.net.relay;
  fresh.relayKey = ui.net.relayKey;
  fresh.viaRelay = ui.net.viaRelay;
  fresh.joinRelay = ui.net.joinRelay;
  ui.net = std::move(fresh);
}

void NetPlay::lost(UiState &ui, std::string text) {
  const bool away = ui.screen == Screen::Gameplay || ui.screen == Screen::Lobby;
  end(ui);
  ui.net.message = std::move(text);
  if (away) {
    ui.modal = Modal::None;
    ui.modalBeforeQuit = Modal::None;
    forgetLeave(ui);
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
      if (retry_) {
        outcomes.push_back({false, kRetryText, app::IntentKind::kCommand});
      } else if (client_->ended()) {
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
    } else if (std::holds_alternative<app::PlayOn>(intent)) {
      if (!host_)
        ui.status = "Only the host can play on.";
      else if (!host_->playOn())
        ui.status = "The mission has not ended.";
    } else if (std::holds_alternative<app::BackToTitle>(intent)) {
      confirmLeave(ui, LeaveTo::Title);
    } else if (std::holds_alternative<app::Quit>(intent)) {
      confirmLeave(ui, LeaveTo::Program);
    } else if (std::holds_alternative<app::LoadRequested>(intent)) {
      ui.status = "A game cannot be loaded during a network game.";
    }
  }
  afterOutcomes(ui, outcomes, game());
  if (client_->hasTurn())
    before_ = client_->game();
}

bool NetPlay::maySave(UiState &ui) const {
  if (!client_ || (host_ && client_->hasTurn()))
    return true;
  ui.status = "Only the host can save the game.";
  return false;
}

std::optional<net::Bytes> NetPlay::save() const {
  if (!host_ || !playing())
    return std::nullopt;
  const auto save = host_->save();
  if (!save)
    return std::nullopt;
  return net::writeNetSave(*save);
}

void NetPlay::shutdown(UiState &ui) {
  take(ui, now_);
  leave(ui);
  // Until a host's goodbye is out, at most kByeMs; a moment for a guest's Leave.
  constexpr int kStepMs = 10;
  for (int ms = 0; ms < static_cast<int>(kByeMs) && !retired_.empty(); ms += kStepMs) {
    pollRetired(now_);
    if (ms >= 200) {
      retired_.erase(
          std::remove_if(
              retired_.begin(),
              retired_.end(),
              [](const Retired &old) { return old.listener == nullptr; }),
          retired_.end());
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(kStepMs));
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
    } else if (key == "relay") {
      view.relay = cleanAddress(value);
    } else if (key == "relaykey") {
      view.relayKey = cleanKey(value);
    } else if (key == "timer") {
      for (const int minutes : kTimerChoices) {
        if (value == std::to_string(minutes))
          view.timerMinutes = minutes;
      }
    }
  }
  view.viaRelay = !view.relayKey.empty();
}

void NetPlay::writeSettings(const NetView &view) {
  if (options_.folder.empty())
    return;
  // A file that cannot be written only means that the fields start empty next time.
  std::ofstream file(settingsPath(options_.folder), std::ios::binary | std::ios::trunc);
  file << "name=" << sanitizeName(view.name) << "\naddress=" << cleanAddress(view.address)
       << "\ntimer=" << view.timerMinutes << "\nrelay=" << cleanAddress(view.relay)
       << "\nrelaykey=" << cleanKey(view.relayKey) << "\n";
}

} // namespace eos::frontend::host
