// The relay under load: a check program that is run by hand against a running eos-relay.
//
//   owi-net-load --relay ADDRESS --key KEY [--games N] [--seconds S] [--quarter-ms MS]
//                [--wrong-codes N] [--silent N] [--largest]
//
// Each of the N games is a host and 3 guests with the links of net/RelayLink.hpp. The frames
// have the sizes of real play and are not the game's: once a quarter the host sends 80 KB to
// each guest, each guest sends 40 moves of 100 bytes in a quarter and the host answers each with
// 200 bytes, and each way there is a small frame every sixth of a quarter. A quarter of 30 s is
// taken for a real game, so the default of 3000 ms is ten times its traffic. Every frame carries
// its number and is compared on arrival; the status is 1 when one is lost, changed or out of
// order, or when a connection ends.
//
// Beside the games, or alone with --games 0: --wrong-codes keeps N connections that join with a
// wrong code, --silent keeps N connections that say nothing, and --largest is a host with the
// key that sends the largest frames without pause, with a guest that never reads.
//
// Each game connects from an address of its own (127.1.x.y), since the relay takes 16 connections
// from one address; the others connect from 127.2.0.x to 127.4.0.x. So the relay has to be on
// this machine.
#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "../net/RelayLink.hpp"
#include "../net/socket/TcpLink.hpp"
#include "../net/wire/Frame.hpp"

namespace {

namespace net = eos::net;
using Clock = std::chrono::steady_clock;

constexpr char kAlphabet[] = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";
constexpr std::size_t kGuests = 3;
constexpr std::size_t kTurnBytes = 80 * 1024;
constexpr std::size_t kMoveBytes = 100;
constexpr std::size_t kAnswerBytes = 200;
constexpr std::size_t kSmallBytes = 16;
constexpr unsigned kMovesPerQuarter = 40;
constexpr std::uint8_t kType = 10; // any type that is not one of the relay's
constexpr std::size_t kHeader = 13; // number, time, guest
constexpr std::uint64_t kDrainMs = 5000;

struct Options {
  std::string relay;
  std::string key;
  std::size_t games{50};
  std::uint64_t seconds{60};
  std::uint64_t quarterMs{3000};
  std::size_t wrongCodes{};
  std::size_t silent{};
  bool largest{};
};

[[noreturn]] void usage() {
  std::fprintf(
      stderr,
      "usage: owi-net-load --relay 127.0.0.1:PORT --key KEY [--games N] [--seconds S]\n"
      "                    [--quarter-ms MS] [--wrong-codes N] [--silent N] [--largest]\n");
  std::exit(2);
}

std::uint64_t number(const std::string &text, std::uint64_t limit) {
  if (text.empty() || text.size() > 9 || text.find_first_not_of("0123456789") != std::string::npos)
    usage();
  const std::uint64_t value = std::strtoull(text.c_str(), nullptr, 10);
  if (value > limit)
    usage();
  return value;
}

Options parse(int argc, char **argv) {
  Options options;
  for (int i = 1; i < argc; ++i) {
    const std::string key = argv[i];
    if (key == "--largest") {
      options.largest = true;
      continue;
    }
    if (++i == argc)
      usage();
    const std::string value = argv[i];
    if (key == "--relay")
      options.relay = value;
    else if (key == "--key")
      options.key = value;
    else if (key == "--games")
      options.games = static_cast<std::size_t>(number(value, 1000));
    else if (key == "--seconds")
      options.seconds = number(value, 86400);
    else if (key == "--quarter-ms")
      options.quarterMs = number(value, 600000);
    else if (key == "--wrong-codes")
      options.wrongCodes = static_cast<std::size_t>(number(value, 2000));
    else if (key == "--silent")
      options.silent = static_cast<std::size_t>(number(value, 2000));
    else
      usage();
  }
  if (options.relay.empty() || options.key.empty() || options.quarterMs < kMovesPerQuarter)
    usage();
  return options;
}

std::uint64_t nowMs() {
  return static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch())
          .count());
}

std::string codeOf(std::size_t n) {
  std::string code(6, 'A');
  for (char &c : code) {
    c = kAlphabet[n % 31];
    n /= 31;
  }
  return code;
}

std::string addressOf(unsigned net, std::size_t n) {
  return "127." + std::to_string(net) + "." + std::to_string(n / 200) + "." +
      std::to_string(n % 200 + 1);
}

std::unique_ptr<net::TcpConnection>
connectFrom(const Options &options, const std::string &from, std::uint32_t limit) {
  return std::make_unique<net::TcpConnection>(options.relay, limit, net::kConnectMs, from);
}

net::OpenRelay dialer(const Options &options, const std::string &from, std::uint32_t limit) {
  return [&options, from, limit]() -> net::RelayDial {
    auto tcp = connectFrom(options, from, limit);
    auto *raw = tcp.get();
    return {std::move(tcp), [raw] { return raw->error(); }};
  };
}

// The bytes that fill the frames, so that each can be compared on arrival.
const net::Bytes &filling() {
  static const net::Bytes bytes = [] {
    net::Bytes made(512 * 1024);
    std::mt19937 random(1);
    for (auto &b : made)
      b = static_cast<std::uint8_t>(random());
    return made;
  }();
  return bytes;
}

struct Totals {
  std::uint64_t sent{};
  std::uint64_t received{};
  std::uint64_t bytes{}; // received
  std::uint64_t bad{};
  std::uint64_t ended{}; // connections that ended
  std::vector<std::uint64_t> delays = std::vector<std::uint64_t>(10001); // by milliseconds
};

// One direction of one guest: what is sent is received, in order and unchanged.
struct Stream {
  std::uint32_t next{}; // to send
  std::uint32_t expected{};

  net::Bytes make(std::size_t size, std::uint8_t guest, Totals &totals) {
    net::Bytes content(std::max(size, kHeader));
    const std::uint32_t n = next++;
    const std::uint64_t at = nowMs();
    std::memcpy(content.data(), &n, sizeof n);
    std::memcpy(content.data() + 4, &at, sizeof at);
    content[12] = guest;
    std::memcpy(content.data() + kHeader, filling().data() + n % 997, content.size() - kHeader);
    ++totals.sent;
    return net::encodeFrame(kType, content);
  }

  // The frame's guest, or -1 when it is not the one that was expected.
  int take(const net::Bytes &whole, Totals &totals) {
    const auto frame = net::unframe(whole, net::limits::kHostFrame);
    if (!frame || frame->content.size() < kHeader) {
      ++totals.bad;
      return -1;
    }
    const net::Bytes &content = frame->content;
    std::uint32_t n = 0;
    std::uint64_t at = 0;
    std::memcpy(&n, content.data(), sizeof n);
    std::memcpy(&at, content.data() + 4, sizeof at);
    if (n != expected ||
        std::memcmp(
            content.data() + kHeader, filling().data() + n % 997, content.size() - kHeader) != 0) {
      ++totals.bad;
      return -1;
    }
    ++expected;
    ++totals.received;
    totals.bytes += whole.size();
    ++totals.delays[std::min<std::uint64_t>(nowMs() - at, totals.delays.size() - 1)];
    return content[12];
  }
};

struct Guest {
  std::unique_ptr<net::RelayGuestLink> link;
  bool open{};
  net::ConnId atHost{}; // 0: the host has not heard of it
  Stream down, up;
  std::uint64_t move{}; // when the next one is due
  std::uint64_t small{};
  std::uint64_t smallDown{};
};

struct Table {
  std::unique_ptr<net::RelayHostLink> host;
  std::array<Guest, kGuests> guests;
  std::map<net::ConnId, std::size_t> seats; // the host's connections
  std::string code;
  std::string from;
  std::uint64_t turn{};
  bool opened{};
};

void tickTable(
    const Options &options,
    Table &table,
    Totals &totals,
    std::uint64_t now,
    bool sending) {
  table.host->setTime(now);
  std::vector<net::LinkEvent> events;
  table.host->poll(events);
  for (const net::LinkEvent &event : events) {
    if (event.kind == net::LinkEvent::Kind::kClosed) {
      ++totals.ended;
    } else if (event.kind == net::LinkEvent::Kind::kFrame) {
      // The first frame of a guest names it.
      const auto frame = net::unframe(event.frame, net::limits::kClientFrame);
      if (!frame || frame->content.size() < kHeader || frame->content[12] >= kGuests) {
        ++totals.bad;
        continue;
      }
      const std::size_t k = frame->content[12];
      Guest &guest = table.guests[k];
      guest.atHost = event.id;
      guest.up.take(event.frame, totals);
      if (frame->content.size() == kMoveBytes) {
        table.host->send(
            event.id, guest.down.make(kAnswerBytes, static_cast<std::uint8_t>(k), totals));
      }
    }
  }
  if (!table.opened && table.host->state() == net::RelayHostLink::State::kOpen) {
    table.opened = true;
    for (Guest &guest : table.guests) {
      guest.link = std::make_unique<net::RelayGuestLink>(
          dialer(options, table.from, net::limits::kHostFrame), table.code);
    }
  }
  bool all = table.opened;
  for (std::size_t k = 0; k < kGuests; ++k) {
    Guest &guest = table.guests[k];
    const auto seat = static_cast<std::uint8_t>(k);
    if (!guest.link) {
      all = false;
      continue;
    }
    guest.link->setTime(now);
    events.clear();
    guest.link->poll(events);
    for (const net::LinkEvent &event : events) {
      if (event.kind == net::LinkEvent::Kind::kClosed) {
        ++totals.ended;
        std::printf("a guest's connection ended: %s\n", guest.link->text().c_str());
        guest.open = false;
      } else if (event.kind == net::LinkEvent::Kind::kOpened) {
        guest.open = true;
        guest.link->send(
            net::RelayGuestLink::kConnection, guest.up.make(kSmallBytes, seat, totals));
        guest.small = now;
        guest.move = now + options.quarterMs * k / (kGuests * kMovesPerQuarter);
      } else {
        guest.down.take(event.frame, totals);
      }
    }
    all = all && guest.open && guest.atHost != 0;
    if (!guest.open || !sending)
      continue;
    const std::uint64_t small = options.quarterMs / 6;
    if (now >= guest.move) {
      guest.move += options.quarterMs / kMovesPerQuarter;
      guest.link->send(net::RelayGuestLink::kConnection, guest.up.make(kMoveBytes, seat, totals));
    }
    if (now >= guest.small + small) {
      guest.small += small;
      guest.link->send(net::RelayGuestLink::kConnection, guest.up.make(kSmallBytes, seat, totals));
    }
    if (guest.atHost != 0) {
      if (guest.smallDown == 0)
        guest.smallDown = now;
      if (now >= guest.smallDown + small) {
        guest.smallDown += small;
        table.host->send(guest.atHost, guest.down.make(kSmallBytes, seat, totals));
      }
    }
  }
  if (all && sending && now >= table.turn) {
    table.turn = (table.turn == 0 ? now : table.turn) + options.quarterMs;
    for (std::size_t k = 0; k < kGuests; ++k) {
      Guest &guest = table.guests[k];
      table.host->send(
          guest.atHost, guest.down.make(kTurnBytes, static_cast<std::uint8_t>(k), totals));
    }
  }
}

// A connection of a stranger, and when it may be made again.
struct Stranger {
  std::unique_ptr<net::TcpConnection> link;
  std::uint64_t again{};
};

struct Strangers {
  std::vector<Stranger> wrong;
  std::vector<Stranger> silent;
  std::uint64_t attempts{};
  std::map<std::string, std::uint64_t> refused; // by the relay's text
  std::uint64_t made{}; // silent connections
  // The host with the key that sends the largest frames, and its guest that never reads.
  Stranger host;
  Stranger guest;
  bool ready{};
  bool joined{};
  std::uint64_t games{};
  std::uint64_t largest{}; // frames
  std::uint64_t pause{};
};

std::string textOfRefusal(const net::Bytes &whole) {
  const auto frame = net::unframe(whole, net::limits::kHostFrame);
  if (!frame)
    return {};
  const auto message = net::decodeRelay(frame->type, frame->content);
  if (const auto *no = message ? std::get_if<net::RelayRefused>(&*message) : nullptr)
    return no->text;
  return {};
}

void tickStrangers(
    const Options &options,
    Strangers &strangers,
    std::uint64_t now,
    std::mt19937 &random) {
  std::vector<net::LinkEvent> events;
  for (std::size_t i = 0; i < strangers.wrong.size(); ++i) {
    Stranger &one = strangers.wrong[i];
    if (!one.link) {
      if (now < one.again)
        continue;
      one.link = connectFrom(options, addressOf(2, i % 40), net::limits::kHostFrame);
      one.again = now + 100;
      ++strangers.attempts;
    }
    events.clear();
    one.link->poll(events);
    for (const net::LinkEvent &event : events) {
      if (event.kind == net::LinkEvent::Kind::kOpened) {
        // No game of the load has a code that begins with 9.
        one.link->send(
            event.id,
            net::relayFrame(net::RelayJoin{net::kRelayProtocol, "9" + codeOf(random()).substr(1)}));
      } else if (event.kind == net::LinkEvent::Kind::kFrame) {
        ++strangers.refused[textOfRefusal(event.frame)];
      } else {
        one.link.reset();
        break;
      }
    }
  }
  for (std::size_t i = 0; i < strangers.silent.size(); ++i) {
    Stranger &one = strangers.silent[i];
    if (!one.link) {
      if (now < one.again)
        continue;
      one.link = connectFrom(options, addressOf(3, i % 40), net::limits::kHostFrame);
      one.again = now + 1000;
      ++strangers.made;
    }
    events.clear();
    one.link->poll(events);
    for (const net::LinkEvent &event : events) {
      if (event.kind == net::LinkEvent::Kind::kClosed) {
        one.link.reset();
        break;
      }
    }
  }
  if (!options.largest)
    return;
  const std::string code = "QQQQQQ";
  if (!strangers.host.link) {
    strangers.host.link = connectFrom(options, addressOf(4, 0), net::limits::kHostFrame);
    strangers.ready = strangers.joined = false;
    strangers.guest.link.reset();
  }
  events.clear();
  strangers.host.link->poll(events);
  for (const net::LinkEvent &event : events) {
    if (event.kind == net::LinkEvent::Kind::kOpened) {
      strangers.host.link->send(
          event.id, net::relayFrame(net::RelayHost{net::kRelayProtocol, options.key, code}));
    } else if (event.kind == net::LinkEvent::Kind::kFrame) {
      const auto frame = net::unframe(event.frame, net::limits::kHostFrame);
      if (frame && frame->type == static_cast<std::uint8_t>(net::RelayType::kReady)) {
        strangers.ready = true;
        ++strangers.games;
      }
    } else {
      strangers.host.link.reset();
      return;
    }
  }
  if (!strangers.ready)
    return;
  if (!strangers.guest.link)
    strangers.guest.link = connectFrom(options, addressOf(4, 1), net::limits::kHostFrame);
  if (!strangers.joined) {
    // Polled until it has joined, then never again.
    events.clear();
    strangers.guest.link->poll(events);
    for (const net::LinkEvent &event : events) {
      if (event.kind == net::LinkEvent::Kind::kOpened) {
        strangers.guest.link->send(
            event.id, net::relayFrame(net::RelayJoin{net::kRelayProtocol, code}));
        strangers.joined = true;
      }
    }
  }
  if (now >= strangers.pause) {
    strangers.pause = now + 10;
    // To the guest that does not read, whose number is the first of the game.
    static const net::Bytes frame = net::relayFrame(
        net::GuestFrame{1, net::encodeFrame(kType, net::Bytes(net::limits::kHostFrame - 1, 0x55))});
    strangers.host.link->send(net::TcpConnection::kConnection, frame);
    ++strangers.largest;
  }
}

std::uint64_t delayAt(const Totals &totals, double share) {
  std::uint64_t left = static_cast<std::uint64_t>(static_cast<double>(totals.received) * share);
  for (std::size_t ms = 0; ms < totals.delays.size(); ++ms) {
    if (totals.delays[ms] >= left && totals.delays[ms] > 0)
      return ms;
    left -= totals.delays[ms];
  }
  return totals.delays.size();
}

int run(const Options &options) {
  Totals totals;
  std::vector<Table> tables(options.games);
  for (std::size_t g = 0; g < tables.size(); ++g) {
    Table &table = tables[g];
    table.code = codeOf(g);
    table.from = addressOf(1, g);
    table.host = std::make_unique<net::RelayHostLink>(
        dialer(options, table.from, net::kRelayToHostFrame), options.key, table.code);
  }
  Strangers strangers;
  strangers.wrong.resize(options.wrongCodes);
  strangers.silent.resize(options.silent);
  std::mt19937 random(2);

  const std::uint64_t start = nowMs();
  const std::uint64_t end = start + options.seconds * 1000;
  std::uint64_t report = start + 60000;
  for (std::uint64_t now = start; now < end + (options.games > 0 ? kDrainMs : 0); now = nowMs()) {
    const bool sending = now < end;
    for (std::size_t g = 0; g < tables.size(); ++g) {
      // The quarters of the games are spread over one quarter.
      const bool mine = now >= start + options.quarterMs * g / tables.size();
      if (mine)
        tickTable(options, tables[g], totals, now, sending);
    }
    tickStrangers(options, strangers, now, random);
    if (now >= report) {
      report += 60000;
      std::printf(
          "%llu s: %llu frames sent, %llu received\n",
          static_cast<unsigned long long>((now - start) / 1000),
          static_cast<unsigned long long>(totals.sent),
          static_cast<unsigned long long>(totals.received));
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }

  std::size_t open = 0;
  for (const Table &table : tables) {
    bool all = table.host->state() == net::RelayHostLink::State::kOpen;
    for (const Guest &guest : table.guests)
      all = all && guest.open;
    open += all ? 1 : 0;
  }
  const std::uint64_t lost = totals.sent - totals.received;
  if (options.games > 0) {
    std::printf(
        "games %zu, open at the end %zu, connections that ended %llu\n"
        "frames sent %llu, received %llu, lost %llu, wrong %llu\n"
        "%.1f MB received, %.2f MB/s\n"
        "delay: half within %llu ms, 99 %% within %llu ms, all within %llu ms\n",
        options.games,
        open,
        static_cast<unsigned long long>(totals.ended),
        static_cast<unsigned long long>(totals.sent),
        static_cast<unsigned long long>(totals.received),
        static_cast<unsigned long long>(lost),
        static_cast<unsigned long long>(totals.bad),
        static_cast<double>(totals.bytes) / 1e6,
        static_cast<double>(totals.bytes) / 1e6 / static_cast<double>(options.seconds),
        static_cast<unsigned long long>(delayAt(totals, 0.5)),
        static_cast<unsigned long long>(delayAt(totals, 0.99)),
        static_cast<unsigned long long>(delayAt(totals, 1.0)));
  }
  if (options.wrongCodes > 0) {
    std::printf(
        "wrong codes: %llu attempts\n", static_cast<unsigned long long>(strangers.attempts));
    for (const auto &[text, count] : strangers.refused)
      std::printf("  %llu x %s\n", static_cast<unsigned long long>(count), text.c_str());
  }
  if (options.silent > 0)
    std::printf("silent connections made: %llu\n", static_cast<unsigned long long>(strangers.made));
  if (options.largest) {
    std::printf(
        "largest frames: %llu sent in %llu games\n",
        static_cast<unsigned long long>(strangers.largest),
        static_cast<unsigned long long>(strangers.games));
  }
  return open == options.games && lost == 0 && totals.bad == 0 && totals.ended == 0 ? 0 : 1;
}

} // namespace

int main(int argc, char **argv) {
  std::setvbuf(stdout, nullptr, _IOLBF, 4096);
  const Options options = parse(argc, argv);
  return run(options);
}
