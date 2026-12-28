// owi-relay: the relay server of network play. It passes the frames of a game between its host
// and its guests and keeps nothing but its log; relay/README.md says how to run it. The games and
// limits are in RelayCore.hpp; this file has the command line, the key file, the log and the
// signals, and the sockets of net/socket/. It never includes the game.

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <map>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#ifndef _WIN32
#include <signal.h>
#include <sys/resource.h>
#include <sys/stat.h>
#endif

#include "../net/socket/TcpLink.hpp"
#include "RelayCore.hpp"

namespace {

using eos::net::LinkEvent;
using eos::net::ListenOptions;
using eos::net::TcpListener;
using eos::relay::RelayCore;
using eos::relay::RelayEvent;
using eos::relay::RelayLimits;

constexpr std::uint16_t kDefaultPort = 24643;
constexpr std::size_t kDefaultMaxGames = 50;
constexpr std::size_t kMaxGamesLimit = 10000;
constexpr std::size_t kKeyMin = 16;
constexpr std::size_t kKeyMax = 64;
// The alphabet of codes, as net/HostSession.cpp has it.
constexpr char kAlphabet[] = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";
constexpr unsigned kAlphabetSize = sizeof kAlphabet - 1;
constexpr std::size_t kNewKeyLength = 32;
// Connections the listener takes above the relay's own limit. With all of the relay's taken, the
// newcomers have to reach the core, which gives them the place of one that has said nothing or
// tells them that it is full. Many can come between two turns of the loop, and twice the whole
// number is kept while closed connections are still being closed.
constexpr std::size_t kSpareConnections = 200;
#ifndef _WIN32
// Open files the relay needs besides its connections: standard input and output, the listening
// socket, the key file, a connection just accepted, and some to spare.
constexpr std::size_t kOwnFiles = 16;
#endif
constexpr std::size_t kRefusalLinesPerSecond = 20;
constexpr std::uint64_t kHourMs = 60u * 60u * 1000u;
constexpr std::uint64_t kLoopSleepMs = 5;
constexpr std::uint64_t kStopWaitMs = 3000;
constexpr const char *kStopText = "The relay stops.";

volatile std::sig_atomic_t gStop = 0;
volatile std::sig_atomic_t gReload = 0;

extern "C" void onStop(int) {
  gStop = 1;
}

#ifndef _WIN32
extern "C" void onReload(int) {
  gReload = 1;
}
#endif

void installSignals() {
#ifndef _WIN32
  struct sigaction stop {};
  stop.sa_handler = onStop;
  sigemptyset(&stop.sa_mask);
  sigaction(SIGTERM, &stop, nullptr);
  sigaction(SIGINT, &stop, nullptr);
  struct sigaction reload {};
  reload.sa_handler = onReload;
  sigemptyset(&reload.sa_mask);
  sigaction(SIGHUP, &reload, nullptr);
#else
  std::signal(SIGINT, onStop);
  std::signal(SIGTERM, onStop);
#endif
}

std::uint64_t steadyMs() {
  return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                        std::chrono::steady_clock::now().time_since_epoch())
                                        .count());
}

void sleepMs(std::uint64_t ms) {
  std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// The UTC time of a log line, as 2026-12-27T10:00:00Z.
std::string stamp() {
  const std::time_t now = std::time(nullptr);
  const std::tm *utc = std::gmtime(&now);
  char text[32] = {};
  if (utc == nullptr || std::strftime(text, sizeof text, "%Y-%m-%dT%H:%M:%SZ", utc) == 0)
    return "----------T--:--:--Z";
  return text;
}

// The keys of the key file, and the line of each in the file (the number in the log).
struct KeySet {
  std::vector<std::string> keys;
  std::vector<std::size_t> lines;
};

// Reads the key file: one key a line, 16 to 64 printable characters; # starts a comment; the
// spaces and carriage returns at the ends of a line are left out. On failure why says what is
// wrong, never a key.
bool readKeys(const std::string &path, KeySet &out, std::string &why) {
#ifndef _WIN32
  struct stat info {};
  if (stat(path.c_str(), &info) != 0) {
    why = "the file cannot be read";
    return false;
  }
  if ((info.st_mode & 077) != 0) {
    why = "others or the group can read it (give it mode 0600)";
    return false;
  }
#endif
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    why = "the file cannot be opened";
    return false;
  }
  KeySet set;
  std::string line;
  std::size_t number = 0;
  while (std::getline(in, line)) {
    ++number;
    const std::size_t hash = line.find('#');
    if (hash != std::string::npos)
      line.erase(hash);
    while (!line.empty() && (line.back() == ' ' || line.back() == '\r'))
      line.pop_back();
    while (!line.empty() && line.front() == ' ')
      line.erase(line.begin());
    if (line.empty())
      continue;
    if (line.size() < kKeyMin || line.size() > kKeyMax) {
      why = "line " + std::to_string(number) + ": a key is 16 to 64 characters";
      return false;
    }
    for (const char c : line) {
      if (c < 0x20 || c > 0x7E) {
        why = "line " + std::to_string(number) + ": a key has a character that is not printable";
        return false;
      }
    }
    set.keys.push_back(line);
    set.lines.push_back(number);
  }
  if (in.bad()) {
    why = "the file cannot be read";
    return false;
  }
  if (set.keys.empty()) {
    why = "the file has no key";
    return false;
  }
  out = std::move(set);
  return true;
}

// The log: a line an event, flushed at once. A refusal is at most kRefusalLinesPerSecond a second;
// the refusals left out are counted in the next refusal line that is written, and in the counts of
// the hour.
class Log {
public:
  Log(const KeySet &keys, std::uint64_t startMs)
      : key_lines_(keys.lines), next_hour_(startMs + kHourMs) {}

  void setKeyLines(const KeySet &keys) {
    key_lines_ = keys.lines;
  }

  void line(const std::string &text) {
    std::printf("%s %s\n", stamp().c_str(), text.c_str());
    std::fflush(stdout);
  }

  void event(const RelayEvent &event, std::uint64_t nowMs) {
    switch (event.kind) {
    case RelayEvent::Kind::kConnected:
      ++counts_.connections;
      return;
    case RelayEvent::Kind::kGameOpened: {
      ++counts_.gamesOpened;
      const std::size_t keyLine = event.key < key_lines_.size() ? key_lines_[event.key] : 0;
      games_[event.game] = Game{nowMs, keyLine};
      line(
          "game " + std::to_string(event.game) + " opened: address " + event.address +
          ", key line " + std::to_string(keyLine));
      return;
    }
    case RelayEvent::Kind::kGuestJoined:
      ++counts_.guestsIn;
      line(
          "guest " + std::to_string(event.guest) + " in: game " + std::to_string(event.game) +
          ", address " + event.address);
      return;
    case RelayEvent::Kind::kRefused:
      refusal(nowMs, "address " + event.address + ": " + event.text);
      return;
    case RelayEvent::Kind::kClosed:
      if (event.game == 0) {
        // A connection that never had a role: the same as a refusal.
        refusal(nowMs, "address " + event.address + ": " + event.text);
      } else if (event.guest != 0) {
        ++counts_.guestsOut;
        line(
            "guest " + std::to_string(event.guest) + " out: game " + std::to_string(event.game) +
            ", address " + event.address + ", " + event.text);
      }
      // A host's end is told by its kGameClosed, which follows.
      return;
    case RelayEvent::Kind::kGameClosed: {
      ++counts_.gamesClosed;
      Game game{nowMs, 0};
      const auto found = games_.find(event.game);
      if (found != games_.end()) {
        game = found->second;
        games_.erase(found);
      }
      const std::uint64_t seconds = nowMs >= game.startMs ? (nowMs - game.startMs) / 1000 : 0;
      line(
          "game " + std::to_string(event.game) + " closed: address " + event.address +
          ", key line " + std::to_string(game.keyLine) + ", after " + std::to_string(seconds) +
          " s, " + std::to_string(event.bytes) + " bytes, " + event.text);
      return;
    }
    }
  }

  // Once an hour: the counts of the hour that passed, which start again at zero.
  void hourly(std::uint64_t nowMs) {
    if (nowMs < next_hour_)
      return;
    next_hour_ += kHourMs;
    line(
        "the last hour: " + std::to_string(counts_.connections) + " connections, " +
        std::to_string(counts_.gamesOpened) + " games opened, " +
        std::to_string(counts_.gamesClosed) + " games closed, " + std::to_string(counts_.guestsIn) +
        " guests in, " + std::to_string(counts_.guestsOut) + " guests out, " +
        std::to_string(counts_.refusals) + " refusals, " + std::to_string(refusals_left_out_) +
        " refusal lines left out");
    counts_ = Counts{};
    refusals_left_out_ = 0;
  }

private:
  struct Counts {
    std::uint64_t connections{};
    std::uint64_t gamesOpened{};
    std::uint64_t gamesClosed{};
    std::uint64_t guestsIn{};
    std::uint64_t guestsOut{};
    std::uint64_t refusals{};
  };
  struct Game {
    std::uint64_t startMs{};
    std::size_t keyLine{};
  };

  void refusal(std::uint64_t nowMs, const std::string &text) {
    ++counts_.refusals;
    const std::uint64_t second = nowMs / 1000;
    if (second != second_) {
      second_ = second;
      in_second_ = 0;
    }
    if (in_second_ >= kRefusalLinesPerSecond) {
      ++refusals_left_out_;
      return;
    }
    ++in_second_;
    std::string text_line = "refused, " + text;
    if (refusals_left_out_ > 0) {
      text_line += " (" + std::to_string(refusals_left_out_) + " refusal lines left out before)";
      refusals_left_out_ = 0;
    }
    line(text_line);
  }

  std::vector<std::size_t> key_lines_;
  std::map<std::uint32_t, Game> games_;
  Counts counts_;
  std::uint64_t next_hour_;
  std::uint64_t second_{};
  std::size_t in_second_{};
  std::uint64_t refusals_left_out_{};
};

struct Options {
  bool help{};
  bool newKey{};
  std::string keys;
  std::uint16_t port{kDefaultPort};
  std::string bind;
  std::size_t maxGames{kDefaultMaxGames};
};

void usage(std::FILE *to) {
  std::fprintf(
      to,
      "usage: owi-relay --keys FILE [--port N] [--bind ADDRESS] [--max-games N]\n"
      "       owi-relay --new-key\n");
}

// A decimal number of at most six digits and no more than max.
bool number(const std::string &text, std::size_t max, std::size_t &out) {
  if (text.empty() || text.size() > 6)
    return false;
  std::size_t value = 0;
  for (const char c : text) {
    if (c < '0' || c > '9')
      return false;
    value = value * 10 + static_cast<std::size_t>(c - '0');
  }
  if (value > max)
    return false;
  out = value;
  return true;
}

// False, with error set when the command line is wrong.
bool parse(int argc, char **argv, Options &options, std::string &error) {
  int count = 0;
  for (int i = 1; i < argc; ++i) {
    std::string name = argv[i];
    std::string value;
    bool hasValue = false;
    const std::size_t eq = name.find('=');
    if (name.compare(0, 2, "--") == 0 && eq != std::string::npos) {
      value = name.substr(eq + 1);
      name = name.substr(0, eq);
      hasValue = true;
    }
    ++count;
    if (name == "--help") {
      options.help = true;
    } else if (name == "--new-key") {
      options.newKey = true;
    } else if (name == "--keys" || name == "--port" || name == "--bind" || name == "--max-games") {
      if (!hasValue) {
        if (i + 1 >= argc) {
          error = name + " needs a value";
          return false;
        }
        value = argv[++i];
      }
      if (name == "--keys") {
        options.keys = value;
      } else if (name == "--bind") {
        options.bind = value;
      } else if (name == "--port") {
        std::size_t port = 0;
        if (!number(value, 65535, port)) {
          error = "--port needs a number from 0 to 65535";
          return false;
        }
        options.port = static_cast<std::uint16_t>(port);
      } else {
        std::size_t games = 0;
        if (!number(value, kMaxGamesLimit, games) || games == 0) {
          error = "--max-games needs a number from 1 to " + std::to_string(kMaxGamesLimit);
          return false;
        }
        options.maxGames = games;
      }
    } else {
      error = "unknown option " + name;
      return false;
    }
  }
  if (options.help)
    return true;
  if (options.newKey) {
    if (count != 1) {
      error = "--new-key stands alone";
      return false;
    }
    return true;
  }
  if (options.keys.empty()) {
    error = "--keys FILE is needed";
    return false;
  }
  return true;
}

// A key of 32 characters of the code's alphabet, from std::random_device.
std::string newKey() {
  // Bytes from the last, incomplete run of the alphabet are drawn again, so no letter is likelier.
  constexpr unsigned kBound = 256 - 256 % kAlphabetSize;
  std::random_device device;
  std::string key;
  while (key.size() < kNewKeyLength) {
    const auto byte = static_cast<unsigned>(device() & 0xFFU);
    if (byte < kBound)
      key.push_back(kAlphabet[byte % kAlphabetSize]);
  }
  return key;
}

#ifndef _WIN32
// Raises the soft limit of open files to wanted, as far as the hard limit allows, which needs no
// rights. A limit that is high enough stays as it is. Returns nothing when the relay may open
// wanted files, and otherwise the line for the log.
std::string raiseFileLimit(std::size_t wanted) {
  const std::string advice =
      ": with many connections it can run out of files and keep players waiting. Start it as a "
      "service with LimitNOFILE, or have the administrator raise the hard limit (ulimit -Hn).";
  struct rlimit limit {};
  if (getrlimit(RLIMIT_NOFILE, &limit) != 0)
    return "cannot read the limit of open files, the relay wants " + std::to_string(wanted) +
        advice;
  const auto want = static_cast<rlim_t>(wanted);
  if (limit.rlim_cur >= want)
    return {};
  struct rlimit raised = limit;
  raised.rlim_cur = std::min(want, limit.rlim_max);
  if (setrlimit(RLIMIT_NOFILE, &raised) == 0)
    limit = raised;
  if (limit.rlim_cur >= want)
    return {};
  return "the relay may open " + std::to_string(limit.rlim_cur) + " files and wants " +
      std::to_string(wanted) + advice;
}
#endif

// The relay itself: 0 when it was stopped by a signal, 1 when it could not start.
int run(const Options &options) {
  std::string why;
  KeySet keys;
  if (!readKeys(options.keys, keys, why)) {
    std::fprintf(stderr, "owi-relay: the key file %s: %s\n", options.keys.c_str(), why.c_str());
    return 1;
  }

  // The limits of the relay: a stranger's frames are 1024 bytes at most, and a host's are the
  // larger limit of the core, which is set when the host is accepted.
  RelayLimits limits;
  limits.games = options.maxGames;
  ListenOptions listen;
  listen.address = options.bind;
  listen.port = options.port;
  listen.receiveLimit = limits.guestFrame;
  listen.connections = limits.connections + kSpareConnections;
  listen.outbound = limits.guestOutbound;
#ifndef _WIN32
  // Before the listener is made, so that it never runs with the lower limit.
  const std::string fileLimit =
      raiseFileLimit(TcpListener::kStreamsPerConnection * listen.connections + kOwnFiles);
#endif
  TcpListener listener(listen);
  if (!listener.ok()) {
    std::fprintf(
        stderr,
        "owi-relay: cannot listen on port %u: %s\n",
        options.port,
        listener.error().c_str());
    return 1;
  }

  installSignals();
  RelayCore core(listener, keys.keys, limits);
  Log log(keys, steadyMs());
  log.line(
      "owi-relay started: listening on port " + std::to_string(listener.port()) + ", protocol 1, " +
      std::to_string(keys.keys.size()) + " keys from " + options.keys + ", up to " +
      std::to_string(options.maxGames) + " games");
#ifndef _WIN32
  if (!fileLimit.empty())
    log.line(fileLimit);
#endif

  while (gStop == 0) {
    if (gReload != 0) {
      gReload = 0;
      KeySet fresh;
      if (readKeys(options.keys, fresh, why)) {
        core.setKeys(fresh.keys);
        keys = fresh;
        log.setKeyLines(keys);
        log.line("keys read again: " + std::to_string(keys.keys.size()) + " keys");
      } else {
        log.line("keys not read again, the keys in force stay: " + why);
      }
    }
    const std::uint64_t now = steadyMs();
    core.tick(now);
    for (const RelayEvent &event : core.takeEvents())
      log.event(event, now);
    log.hourly(now);
    sleepMs(kLoopSleepMs);
  }

  core.closeAll(kStopText);
  for (const RelayEvent &event : core.takeEvents())
    log.event(event, steadyMs());
  // Waits for what is still to be sent to go out, for a few seconds.
  const std::uint64_t until = steadyMs() + kStopWaitMs;
  while (listener.streams() > 0 && steadyMs() < until) {
    std::vector<LinkEvent> ignored;
    listener.poll(ignored);
    sleepMs(kLoopSleepMs);
  }
  log.line("owi-relay stopped");
  return 0;
}

} // namespace

int main(int argc, char **argv) {
  Options options;
  std::string error;
  if (!parse(argc, argv, options, error)) {
    if (!error.empty())
      std::fprintf(stderr, "owi-relay: %s\n", error.c_str());
    usage(stderr);
    return 2;
  }
  if (options.help) {
    usage(stdout);
    return 0;
  }
  if (options.newKey) {
    std::printf("%s\n", newKey().c_str());
    return 0;
  }
  return run(options);
}
