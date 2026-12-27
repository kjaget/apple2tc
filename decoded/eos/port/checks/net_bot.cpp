// A player of a network game without a window (P17 T8), for a person who tests alone and for
// trying several programs on one machine.
//
//   owi-net-bot host --players N --port P --code CODE --quarters Q --seed S [--slow MS]
//                    [--shuttles 0|1] [--experts N]
//   owi-net-bot join ADDRESS CODE --quarters Q --seed S [--slow MS]
//   owi-net-bot host ... --relay ADDRESS --key KEY
//   owi-net-bot join CODE --relay ADDRESS --quarters Q --seed S [--slow MS]
//
// With --relay the host opens its game on that relay as well (port 24643 when the address has
// none), and a guest joins through it. A guest that loses the relay tries again every 5 s for 2
// minutes and says whether its copy came back as it was.
//
// It first prints its build: the version and the fingerprint in 16 hex digits. --shuttles sets
// the Shuttle rule (0 by default). --experts N makes the first N computer seats Experts (0 by
// default, at most 3); people and experts together are at most 4.
//
// It makes random moves, ends its quarters and prints one line for each quarter: the CRC of its
// copy, and the CRC of what every seat sees alike (without gifts and Shuttle loads). The host
// also prints the longest single settlement, the host tick in which the quarter changed.
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "../net/RelayLink.hpp"
#include "../net/SeatView.hpp"
#include "../net/socket/LanList.hpp"
#include "../net/socket/TcpLink.hpp"
#include "NetGame.hpp"
#include "RandomPlay.hpp"
#include "Require.hpp"

namespace {

namespace net = eos::net;
using eos::checks::netSetup;
using eos::checks::randomCommand;
using Clock = std::chrono::steady_clock;

constexpr char kAlphabet[] = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";
constexpr unsigned kMoves = 8; // accepted, at most, in a quarter
constexpr unsigned kAttempts = 400;
constexpr std::uint16_t kRelayPort = 24643;
constexpr std::uint64_t kRetryEveryMs = 5000;
constexpr std::uint64_t kRetryForMs = 120000;

struct Options {
  bool host{};
  std::string address;
  std::string code;
  std::string relay; // empty: no relay
  std::string key; // the host's relay key
  std::size_t players{2};
  std::uint16_t port{net::kTcpPort};
  unsigned quarters{4};
  unsigned seed{1};
  unsigned slow{}; // milliseconds between moves
  bool shuttles{};
  unsigned experts{}; // the first computer seats after the people
};

[[noreturn]] void usage() {
  std::fprintf(
      stderr,
      "usage: owi-net-bot host --players N --port P --code CODE --quarters Q --seed S\n"
      "                        [--shuttles 0|1] [--experts N]\n"
      "       owi-net-bot join ADDRESS CODE --quarters Q --seed S\n"
      "       owi-net-bot join CODE --relay ADDRESS --quarters Q --seed S\n"
      "       The host takes --relay ADDRESS --key KEY to open the game on a relay too.\n"
      "       --slow MS waits between moves. CODE is 6 of %s.\n"
      "       --shuttles 0 (default) or 1. --experts 0 (default) to 3: the first N computer\n"
      "       seats are Experts. People and experts together are at most 4.\n",
      kAlphabet);
  std::exit(2);
}

unsigned number(const std::string &text, unsigned limit) {
  if (text.empty() || text.size() > 9 || text.find_first_not_of("0123456789") != std::string::npos)
    usage();
  const unsigned long value = std::strtoul(text.c_str(), nullptr, 10);
  if (value > limit)
    usage();
  return static_cast<unsigned>(value);
}

Options parse(int argc, char **argv) {
  Options options;
  std::vector<std::string> words(argv + 1, argv + argc);
  if (words.empty())
    usage();
  std::size_t i = 1;
  if (words[0] == "host") {
    options.host = true;
  } else if (words[0] == "join" && words.size() >= 3 && words[2].rfind("--", 0) == 0) {
    options.code = words[1]; // through a relay: there is no address of the host
    i = 2;
  } else if (words[0] == "join" && words.size() >= 3) {
    options.address = words[1];
    options.code = words[2];
    i = 3;
  } else {
    usage();
  }
  for (; i + 1 < words.size(); i += 2) {
    const std::string &key = words[i];
    const std::string &value = words[i + 1];
    if (key == "--players" && options.host)
      options.players = number(value, 4);
    else if (key == "--port" && options.host)
      options.port = static_cast<std::uint16_t>(number(value, 0xFFFF));
    else if (key == "--code" && options.host)
      options.code = value;
    else if (key == "--relay")
      options.relay = value;
    else if (key == "--key" && options.host)
      options.key = value;
    else if (key == "--quarters")
      options.quarters = number(value, 1000);
    else if (key == "--seed")
      options.seed = number(value, 0xFFFF);
    else if (key == "--slow")
      options.slow = number(value, 60000);
    else if (key == "--shuttles" && options.host)
      options.shuttles = number(value, 1) == 1;
    else if (key == "--experts" && options.host)
      options.experts = number(value, 3);
    else
      usage();
  }
  if (i != words.size() || options.code.size() != 6 || options.players < 1)
    usage();
  if (options.players + options.experts > 4)
    usage();
  if (options.host ? options.relay.empty() != options.key.empty()
                   : options.address.empty() == options.relay.empty())
    usage();
  for (char &c : options.code) {
    if (c >= 'a' && c <= 'z')
      c = static_cast<char>(c - 'a' + 'A');
  }
  if (options.code.find_first_not_of(kAlphabet) != std::string::npos)
    usage();
  return options;
}

std::uint64_t nowMs() {
  return static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch())
          .count());
}

// The host draws the code one byte a letter, then the game's id and the tokens: give it the
// letters of the chosen code first.
net::RandomBytes chosenCode(const std::string &code) {
  auto letters = std::make_shared<std::size_t>(0);
  return [code, letters](std::uint8_t *data, std::size_t size) {
    std::random_device device;
    for (std::size_t i = 0; i < size; ++i) {
      if (size == 1 && *letters < code.size())
        data[i] = static_cast<std::uint8_t>(std::string(kAlphabet).find(code[(*letters)++]));
      else
        data[i] = static_cast<std::uint8_t>(device() & 0xFFU);
    }
  };
}

// A new connection to the relay, as the program makes it.
net::OpenRelay relayDialer(const std::string &name, std::uint32_t receiveLimit) {
  return [name, receiveLimit]() -> net::RelayDial {
    const auto target = net::parseTarget(name, kRelayPort);
    if (!target)
      return {nullptr, [] { return std::string("That is not a relay's name."); }};
    const bool six = target->host.find(':') != std::string::npos;
    auto tcp = std::make_unique<net::TcpConnection>(
        (six ? "[" + target->host + "]" : target->host) + ":" + std::to_string(target->port),
        receiveLimit);
    auto *raw = tcp.get();
    return {std::move(tcp), [raw] { return raw->error(); }};
  };
}

struct Bot {
  Options options;
  std::unique_ptr<net::TcpListener> listener;
  net::MemoryLink::Pair local;
  std::unique_ptr<net::RelayHostLink> relayHost; // before the session that uses it
  std::unique_ptr<net::RelayGuestLink> relayGuest;
  std::string relayText;
  std::unique_ptr<net::HostSession> host;
  std::unique_ptr<net::LanHost> lan;
  std::unique_ptr<net::TcpConnection> connection;
  std::unique_ptr<net::ClientSession> client;
  std::mt19937 random;
  unsigned printed{};
  double longestSettleMs{}; // the longest host tick in which the quarter changed
  // A guest of a relay that has lost it: its copy then, and when to try next and to give up.
  std::optional<eos::state::Blob> before;
  unsigned beforeQuarter{};
  std::uint64_t nextTry{};
  std::uint64_t giveUp{};
  net::Token token{};

  explicit Bot(const Options &chosen) : options(chosen), random(chosen.seed) {
    if (!options.host) {
      connect({});
      return;
    }
    listener = std::make_unique<net::TcpListener>(options.port);
    if (!listener->ok()) {
      std::fprintf(stderr, "cannot listen: %s\n", listener->error().c_str());
      std::exit(1);
    }
    local = net::MemoryLink::pair();
    auto setup = netSetup(options.seed, options.players, options.shuttles);
    for (std::size_t p = options.players; p < options.players + options.experts; ++p)
      setup.players[p].level = eos::game::ComputerLevel::kExpert;
    setup.players[0].name = "Bot host";
    std::vector<net::Link *> links{listener.get()};
    if (!options.relay.empty()) {
      relayHost = std::make_unique<net::RelayHostLink>(
          relayDialer(options.relay, net::kRelayToHostFrame), options.key, std::string());
      links.push_back(relayHost.get());
    }
    host = std::make_unique<net::HostSession>(setup, chosenCode(options.code), *local.first, links);
    EOS_REQUIRE(host->code() == options.code);
    if (relayHost)
      relayHost->setCode(options.code);
    client = std::make_unique<net::ClientSession>(*local.second, options.code, "Bot host");
    lan = std::make_unique<net::LanHost>();
    std::printf("hosting on port %u, code %s\n", listener->port(), options.code.c_str());
  }

  // A guest's connection, direct or through the relay.
  void connect(const net::Token &token) {
    client.reset(); // before the link it uses
    net::Link *link = nullptr;
    if (options.relay.empty()) {
      connection = std::make_unique<net::TcpConnection>(options.address);
      link = connection.get();
    } else {
      relayGuest = std::make_unique<net::RelayGuestLink>(
          relayDialer(options.relay, net::limits::kHostFrame), options.code);
      relayGuest->setTime(nowMs());
      link = relayGuest.get();
    }
    client =
        std::make_unique<net::ClientSession>(*link, options.code, "Bot", net::thisBuild(), token);
  }

  void tick() {
    const std::uint64_t now = nowMs();
    if (relayHost)
      relayHost->setTime(now);
    if (relayGuest)
      relayGuest->setTime(now);
    client->tick(now);
    if (!host)
      return;
    const auto quarter = host->game().state().quarter;
    const auto began = Clock::now();
    host->tick(now);
    if (host->game().state().quarter != quarter) {
      const double ms = std::chrono::duration<double, std::milli>(Clock::now() - began).count();
      longestSettleMs = std::max(longestSettleMs, ms);
    }
    client->tick(now);
    if (relayHost) {
      if (relayHost->takeCodeInUse() && host->newCode()) {
        relayHost->setCode(host->code());
        std::printf("the relay has this code already, the new one is %s\n", host->code().c_str());
      }
      if (relayHost->text() != relayText) {
        relayText = relayHost->text();
        std::printf("relay: %s\n", relayText.c_str());
      }
    }
    if (lan && lan->ok()) {
      const net::Roster roster = host->roster();
      net::LanInfo info;
      info.protocol = net::kProtocol;
      info.fingerprint = net::thisBuild().fingerprint;
      info.tcpPort = listener->port();
      info.mission = roster.mission;
      info.phase = static_cast<std::uint8_t>(roster.phase);
      for (const auto &seat : roster.seats) {
        if (seat.kind == eos::game::PlayerKind::kHuman && seat.presence == net::Presence::kOpen)
          ++info.openSeats;
      }
      info.name = "Bot host";
      lan->setInfo(info);
      lan->poll(now);
    }
  }

  void wait(unsigned ms) {
    const auto end = Clock::now() + std::chrono::milliseconds(ms);
    do {
      tick();
      std::this_thread::sleep_for(std::chrono::milliseconds(2));
    } while (Clock::now() < end);
  }

  void print(unsigned quarter) {
    auto state = client->game().state();
    const auto mine = eos::checks::saved(state);
    state.gift_results.clear();
    for (auto &vehicle : state.vehicles)
      vehicle.loads.clear();
    std::printf(
        "quarter %u: copy %08x, shared %08x\n",
        quarter,
        net::crc32(mine),
        net::crc32(eos::checks::saved(state)));
  }

  void playQuarter() {
    const unsigned wanted = random() % (kMoves + 1);
    unsigned accepted = 0;
    for (unsigned n = 0; n < kAttempts && accepted < wanted && !client->ended() &&
         client->status() == net::ClientSession::Status::kJoined;
         ++n) {
      const auto &state = client->game().state();
      if (!client->apply(randomCommand(random, state, client->seat(), state.play.shuttles))
               .accepted)
        continue;
      ++accepted;
      wait(options.slow);
    }
    if (client->endQuarter())
      tick();
  }

  // Whether another person's seat is still taken by a program that is here.
  bool othersHere() const {
    const net::Roster roster = host->roster();
    for (std::size_t p = 1; p < roster.seats.size(); ++p) {
      if (roster.seats[p].kind == eos::game::PlayerKind::kHuman &&
          roster.seats[p].presence == net::Presence::kHere)
        return true;
    }
    return false;
  }

  // A guest of a relay that lost its connection: true while it goes on trying.
  bool tryAgain() {
    const std::string &text = client->closedText();
    const bool lost =
        text == "The connection to the host is lost." || text == "The host does not answer.";
    if (host || options.relay.empty() || !lost || (!before && !client->hasTurn()))
      return false;
    const std::uint64_t now = nowMs();
    if (!before) {
      before = eos::checks::saved(client->game().state());
      beforeQuarter = client->game().state().quarter;
      nextTry = now + kRetryEveryMs;
      giveUp = now + kRetryForMs;
      token = client->token();
      std::printf("connection lost, trying again\n");
    } else if (now >= giveUp) {
      return false;
    } else if (now >= nextTry) {
      nextTry = now + kRetryEveryMs;
      connect(token);
    }
    return true;
  }

  int run() {
    bool finished = false;
    while (!finished) {
      wait(5);
      if (client->status() == net::ClientSession::Status::kClosed) {
        if (tryAgain())
          continue;
        std::string text = client->closedText();
        if (connection && !client->hasTurn() && !connection->error().empty())
          text = connection->error();
        std::printf("closed: %s\n", text.c_str());
        return 1;
      }
      if (host && host->roster().phase == net::RosterPhase::kLobby) {
        (void)host->start(); // false while a seat is open
        continue;
      }
      const auto why = client->takeTurnStart();
      if (const auto refusal = client->takeRefusal())
        std::printf("refused: %s\n", refusal->c_str());
      if (!why)
        continue;
      if (before) {
        if (client->game().state().quarter != beforeQuarter)
          std::printf("back: the quarter was settled meanwhile\n");
        else if (eos::checks::saved(client->game().state()) == *before)
          std::printf("back: the copy is as it was\n");
        else
          std::printf("back: the copy is DIFFERENT\n");
        before.reset();
        // A settlement that was missed while away is counted.
        const unsigned settled = client->game().state().quarter - 1U;
        if (settled > printed)
          print(printed = settled);
      }
      if (*why == net::TurnWhy::kNextQuarter)
        print(++printed);
      finished =
          printed >= options.quarters || client->game().phase() != eos::game::Phase::kPlayerTurn;
      if (!finished && !client->ended())
        playQuarter();
    }
    if (host) {
      // The others get the last quarter before this program goes.
      const auto end = Clock::now() + std::chrono::seconds(10);
      while (othersHere() && Clock::now() < end)
        wait(20);
      std::printf(
          "moves refused at settling %zu, copies that differed %zu\n",
          host->refusedAtSettle(),
          host->differences());
      std::printf("longest settlement %.1f ms\n", longestSettleMs);
      if (relayHost) {
        host->close("The host has ended the game.");
        relayHost->stop();
        wait(500);
      }
      return host->refusedAtSettle() == 0 && host->differences() == 0 ? 0 : 1;
    }
    client->leave();
    wait(200);
    return 0;
  }
};

} // namespace

int main(int argc, char **argv) {
  std::setvbuf(stdout, nullptr, _IOLBF, 4096);
  const Options options = parse(argc, argv);
  const net::BuildInfo build = net::thisBuild();
  std::printf("build %s ", build.version.c_str());
  for (const std::uint8_t byte : build.fingerprint)
    std::printf("%02x", byte);
  std::printf("\n");
  Bot bot(options);
  return bot.run();
}
