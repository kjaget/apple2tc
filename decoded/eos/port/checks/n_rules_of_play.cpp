// What the host refuses or ignores (P17 T5): a Hello that does not fit, moves that come twice,
// late or for another seat, a copy that was changed, taking an end back, and the limits.
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "NetGame.hpp"
#include "RandomPlay.hpp"
#include "Require.hpp"

namespace {

using namespace eos::checks;
namespace net = eos::net;
namespace limits = eos::net::limits;
using Status = net::ClientSession::Status;
using eos::model::Megacredits;

// A client end that sends what it is told to, to see what the host makes of it.
struct Raw {
  net::Link &link;
  std::vector<net::Message> got{};
  bool closed{};

  void poll() {
    std::vector<net::LinkEvent> events;
    link.poll(events);
    for (const auto &event : events) {
      if (event.kind == net::LinkEvent::Kind::kClosed)
        closed = true;
      if (event.kind != net::LinkEvent::Kind::kFrame)
        continue;
      const auto frame = net::unframe(event.frame, limits::kHostFrame);
      EOS_REQUIRE(frame);
      const auto message = net::decode(frame->type, frame->content);
      EOS_REQUIRE(message);
      got.push_back(*message);
    }
  }
  void send(const net::Message &message) {
    net::sendMessage(link, net::MemoryLink::kConnection, message);
  }
  template <typename T>
  std::vector<T> all() const {
    std::vector<T> result;
    for (const auto &message : got) {
      if (const auto *one = std::get_if<T>(&message))
        result.push_back(*one);
    }
    return result;
  }
};

net::Hello helloFor(const std::string &code, const std::string &name) {
  const auto build = testBuild();
  net::Hello hello;
  hello.header = {net::kMagic, net::kProtocol, build.version, build.fingerprint};
  hello.code = code;
  hello.name = name;
  return hello;
}

// A table with a new host whose links are not yet used by any client.
std::unique_ptr<NetGame> lobby(std::size_t people) {
  return std::make_unique<NetGame>(netSetup(1, people, false), 7);
}

void refusals() {
  // Each case on its own host: a memory link has one connection.
  const auto ask = [](const auto &change) {
    auto table = lobby(2);
    Raw raw{*table->links[1].second};
    auto hello = helloFor(table->host->code(), "Ann");
    change(hello);
    raw.send(hello);
    table->host->tick(++table->now);
    raw.poll();
    const auto refused = raw.all<net::Refused>();
    EOS_REQUIRE(refused.size() == 1 && raw.closed);
    std::cout << "n_rules_of_play: refused: " << refused.front().text << '\n';
    return refused.front().text;
  };
  EOS_REQUIRE(ask([](net::Hello &h) { h.code = "AAAAAA"; }) == "Wrong code.");
  EOS_REQUIRE(ask([](net::Hello &h) {
                h.header.protocol = net::kProtocol - 1;
              }) == "Your game is too old for this host. Update it to version 0.2 to join.");
  EOS_REQUIRE(
      ask([](net::Hello &h) {
        h.header.protocol = net::kProtocol + 1;
        h.header.version = "9.9";
      }) == "The host's game is too old for yours. The host needs to update it to version 9.9.");
  // Another build with the same protocol gets as far as the code.
  EOS_REQUIRE(ask([](net::Hello &h) {
                h.header.version = "0.1";
                h.header.fingerprint = {0x5e, 0x6f, 0x7a, 0x8b};
                h.code = "AAAAAA";
              }) == "Wrong code.");

  // No open seat: one seat, which is the host player's.
  auto full = lobby(1);
  auto other = helloFor(full->host->code(), "Ann");
  Raw raw{*full->links[1].second};
  raw.send(other);
  full->host->tick(++full->now);
  raw.poll();
  EOS_REQUIRE(raw.all<net::Refused>().size() == 1);
  EOS_REQUIRE(raw.all<net::Refused>().front().text == "No open seat.");
  std::cout << "n_rules_of_play: refused: No open seat.\n";

  // The code counts in both cases, and a joiner's name is the player's.
  auto table = lobby(2);
  EOS_REQUIRE(table->join("Ann").status() == Status::kJoined);
  std::string lower = table->host->code();
  for (char &c : lower)
    c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
  EOS_REQUIRE(lower.size() == 6);
  EOS_REQUIRE(!table->host->start()); // a seat is open
  table->clients.push_back(
      std::make_unique<net::ClientSession>(*table->links[1].second, lower, "Bea", testBuild()));
  table->pump();
  auto &second = *table->clients[1];
  EOS_REQUIRE(second.status() == Status::kJoined && second.seat() == 1);
  EOS_REQUIRE(second.roster() && second.roster()->seats[1].name == "Bea");

  // Leave in the lobby: the seat is open again.
  second.leave();
  table->pump();
  EOS_REQUIRE(table->host->roster().seats[1].presence == net::Presence::kOpen);
  EOS_REQUIRE(table->host->roster().seats[1].name == "Seat 2");
  EOS_REQUIRE(!table->host->start());
}

// A started game of two people with money, on a table.
std::unique_ptr<NetGame> started() {
  auto table = lobby(2);
  table->join("Ann");
  table->join("Bea");
  EOS_REQUIRE(table->host->start());
  table->pump();
  Controller rich;
  EOS_REQUIRE(static_cast<bool>(rich.load(saved(table->host->game().state()))));
  edit(rich, 3);
  EOS_REQUIRE(table->host->replaceStart(saved(rich.game().state())));
  table->pump();
  return table;
}

Command deposit(std::size_t player, std::uint32_t ticks) {
  return Bank{
      player,
      eos::game::finance::BankOperation::kDeposit,
      Megacredits::from_ticks_unchecked(ticks)};
}

void rawClient() {
  // The second seat is a raw client, so that it can send what a ClientSession never does.
  auto table = lobby(2);
  table->join("Ann");
  Raw raw{*table->links[1].second};
  raw.send(helloFor(table->host->code(), "Bea"));
  table->pump();
  EOS_REQUIRE(table->host->start());
  table->pump();
  raw.poll();
  auto turns = raw.all<net::TurnStart>();
  EOS_REQUIRE(turns.size() == 1 && turns.back().why == net::TurnWhy::kNewGame);
  const std::uint32_t epoch = turns.back().epoch;

  net::Move move;
  move.command = deposit(0, 100); // the seat comes from the connection
  const auto seatCopy = [&](const std::vector<net::Move> &moves) {
    Controller copy;
    EOS_REQUIRE(static_cast<bool>(copy.load(turns.back().state)));
    for (const auto &one : moves) {
      const auto command = net::commandOf(one, copy.game().state(), 1);
      EOS_REQUIRE(command && copy.process(*command));
    }
    return saved(copy.game().state());
  };
  const auto step = [&](const net::Message &message) {
    raw.got.clear();
    raw.send(message);
    table->pump();
    raw.poll();
  };
  const auto resent = [&](const std::string &text) {
    EOS_REQUIRE(raw.all<net::MoveRefused>().size() == 1);
    EOS_REQUIRE(raw.all<net::MoveRefused>().front().text == text);
    turns = raw.all<net::TurnStart>();
    EOS_REQUIRE(turns.size() == 1 && turns.back().why == net::TurnWhy::kCatchingUp);
    std::cout << "n_rules_of_play: move refused: " << text << '\n';
  };

  // A move twice: the second is ignored.
  step(net::Command{epoch, 1, move});
  step(net::Command{epoch, 1, move});
  EOS_REQUIRE(raw.all<net::MoveRefused>().empty() && raw.all<net::TurnStart>().empty());

  // A foreign station: refused, and the seat gets its one move again.
  net::Move foreign;
  foreign.command = ShiftStation{1, 0, ShiftStation::Direction::kUp};
  foreign.station = table->host->game().state().stations.front().id.value();
  EOS_REQUIRE(foreign.station < 32); // of seat 0
  step(net::Command{epoch, 2, foreign});
  resent(eos::game::kRefusedText);
  EOS_REQUIRE(turns.back().moves.size() == 1 && !turns.back().ended);
  const std::uint32_t next = turns.back().epoch;
  EOS_REQUIRE(next > epoch);

  // An old epoch: ignored, and it counts for nothing.
  step(net::Command{epoch, 3, move});
  EOS_REQUIRE(raw.all<net::MoveRefused>().empty() && raw.all<net::TurnStart>().empty());
  step(net::EndQuarter{epoch, 1, 0});
  EOS_REQUIRE(table->host->roster().seats[1].progress == net::SeatProgress::kPlaying);

  // A wrong count: not ended.
  step(net::EndQuarter{next, 7, 0});
  turns = raw.all<net::TurnStart>();
  EOS_REQUIRE(turns.size() == 1 && turns.back().why == net::TurnWhy::kCatchingUp);
  EOS_REQUIRE(table->host->roster().seats[1].progress == net::SeatProgress::kPlaying);
  const std::uint32_t third = turns.back().epoch;

  const auto crc = net::crc32(seatCopy(turns.back().moves));
  step(net::EndQuarter{third, 1, crc});
  EOS_REQUIRE(table->host->roster().seats[1].progress == net::SeatProgress::kEnded);
  EOS_REQUIRE(table->host->differences() == 0);

  // A move after EndQuarter.
  step(net::Command{third, 1, move});
  resent("You have ended the quarter.");
  EOS_REQUIRE(turns.back().ended && turns.back().moves.size() == 1);
  EOS_REQUIRE(table->host->roster().seats[1].progress == net::SeatProgress::kEnded);

  // A Ping is answered; a message that only a host sends closes the connection.
  step(net::Ping{42});
  EOS_REQUIRE(raw.all<net::Pong>().size() == 1 && raw.all<net::Pong>().front().value == 42);
  step(net::Bye{"x"});
  EOS_REQUIRE(raw.closed);
  EOS_REQUIRE(table->host->roster().seats[1].presence == net::Presence::kAway);
  EOS_REQUIRE(table->host->roster().seats[1].progress == net::SeatProgress::kEnded);
}

void changedCopy() {
  auto table = started();
  auto &client = *table->clients[1];
  GameState richer = client.game().state();
  richer.players[1].cash = Megacredits::from_ticks_unchecked(900000);
  EOS_REQUIRE(client.copy().load(saved(richer)).accepted);
  EOS_REQUIRE(client.apply(deposit(1, 500000)).accepted);
  (void)client.takeTurnStart();
  table->pump();
  const auto text = client.takeRefusal();
  EOS_REQUIRE(text && !text->empty());
  std::cout << "n_rules_of_play: changed copy, move refused: " << *text << '\n';
  EOS_REQUIRE(client.takeTurnStart() == net::TurnWhy::kCatchingUp);
  EOS_REQUIRE(hasView(*table, client));

  // What the session refuses itself, with nothing sent.
  EOS_REQUIRE(client.apply(deposit(0, 10)).reason == eos::game::kNotYourTurnStatus);
  EOS_REQUIRE(!client.apply(Command{NextQuarter{}}).accepted);
  EOS_REQUIRE(client.endQuarter() && !client.endQuarter());
  EOS_REQUIRE(client.apply(deposit(1, 10)).reason == "You have ended the quarter.");
}

void takeBack() {
  auto table = started();
  auto &first = *table->clients[0];
  auto &second = *table->clients[1];
  const auto quarter = table->host->game().state().quarter;

  // Before the last player ends: the quarter goes on.
  EOS_REQUIRE(first.endQuarter());
  table->pump();
  EOS_REQUIRE(table->host->roster().seats[0].progress == net::SeatProgress::kEnded);
  EOS_REQUIRE(second.roster()->seats[0].progress == net::SeatProgress::kEnded);
  EOS_REQUIRE(first.takeBack() && !first.takeBack());
  EOS_REQUIRE(first.apply(deposit(0, 100)).accepted);
  EOS_REQUIRE(second.endQuarter());
  table->pump();
  EOS_REQUIRE(table->host->game().state().quarter == quarter);

  // After: the host has settled, and the TakeBack comes too late.
  (void)first.takeTurnStart();
  EOS_REQUIRE(first.endQuarter());
  table->host->tick(++table->now);
  EOS_REQUIRE(table->host->game().state().quarter == quarter + 1);
  EOS_REQUIRE(first.takeBack());
  table->pump();
  EOS_REQUIRE(first.takeTurnStart() == net::TurnWhy::kNextQuarter && !first.ended());
  EOS_REQUIRE(table->host->game().state().quarter == quarter + 1);
  EOS_REQUIRE(table->host->roster().seats[0].progress == net::SeatProgress::kPlaying);
  EOS_REQUIRE(hasView(*table, first) && hasView(*table, second));
  EOS_REQUIRE(table->host->differences() == 0 && table->host->refusedAtSettle() == 0);

  // Restart: the mission from its first quarter.
  EOS_REQUIRE(table->host->restart());
  table->pump();
  EOS_REQUIRE(first.takeTurnStart() == net::TurnWhy::kRestart);
  EOS_REQUIRE(table->host->game().state().quarter == quarter);
  EOS_REQUIRE(hasView(*table, first) && hasView(*table, second));

  // The mission ends, and the host plays on: everybody is on turn again in the same quarter.
  EOS_REQUIRE(!table->host->playOn());
  GameState last = table->host->game().state();
  last.quarter = last.mission.quarter_limit != 0 ? last.mission.quarter_limit : last.quarter;
  last.players[0].tech_points = last.players[0].mission_points = 60000;
  EOS_REQUIRE(table->host->replaceStart(saved(last)));
  table->pump();
  EOS_REQUIRE(first.endQuarter() && second.endQuarter());
  table->pump();
  EOS_REQUIRE(table->host->roster().phase == net::RosterPhase::kMissionOver);
  EOS_REQUIRE(first.takeTurnStart() == net::TurnWhy::kNextQuarter);
  EOS_REQUIRE(first.game().phase() == eos::game::Phase::kMissionEnd);
  EOS_REQUIRE(!first.apply(deposit(0, 10)).accepted);
  const auto after = table->host->game().state().quarter;
  EOS_REQUIRE(table->host->playOn() && !table->host->playOn());
  table->pump();
  EOS_REQUIRE(table->host->roster().phase == net::RosterPhase::kPlaying);
  EOS_REQUIRE(first.takeTurnStart() == net::TurnWhy::kCatchingUp && !first.ended());
  EOS_REQUIRE(first.game().phase() == eos::game::Phase::kPlayerTurn);
  EOS_REQUIRE(hasView(*table, first) && hasView(*table, second));
  EOS_REQUIRE(first.apply(deposit(0, 10)).accepted);
  EOS_REQUIRE(first.endQuarter() && second.endQuarter());
  table->pump();
  EOS_REQUIRE(table->host->game().state().quarter == after + 1);
  EOS_REQUIRE(table->host->roster().phase == net::RosterPhase::kPlaying);
  EOS_REQUIRE(hasView(*table, first) && hasView(*table, second));

  // A client that leaves a game is away, and the game waits.
  second.leave();
  table->pump();
  EOS_REQUIRE(table->host->roster().seats[1].presence == net::Presence::kAway);
  EOS_REQUIRE(first.endQuarter());
  table->pump();
  EOS_REQUIRE(table->host->game().state().quarter == after + 1);
}

void abuse() {
  // A Hello within 5 s.
  {
    auto table = lobby(2);
    Raw raw{*table->links[1].second};
    table->host->tick(1000);
    table->host->tick(1000 + limits::kHelloMs - 1);
    raw.poll();
    EOS_REQUIRE(!raw.closed);
    table->host->tick(1000 + limits::kHelloMs);
    raw.poll();
    EOS_REQUIRE(raw.closed);
  }
  // 200 frames saved up, then the connection is closed.
  {
    auto table = lobby(2);
    Raw raw{*table->links[1].second};
    raw.send(helloFor(table->host->code(), "Bea"));
    table->host->tick(1000);
    for (std::uint32_t i = 1; i < limits::kFrameBurst; ++i)
      raw.send(net::Ping{i});
    table->host->tick(1000);
    raw.poll();
    EOS_REQUIRE(!raw.closed);
    raw.send(net::Ping{0});
    table->host->tick(1000);
    raw.poll();
    EOS_REQUIRE(raw.closed);
  }
  // A silent peer is closed after 45 s.
  {
    auto table = lobby(2);
    Raw raw{*table->links[1].second};
    raw.send(helloFor(table->host->code(), "Bea"));
    table->host->tick(1000);
    table->host->tick(1000 + limits::kSilentMs - 1);
    raw.poll();
    EOS_REQUIRE(!raw.closed && !raw.all<net::Ping>().empty());
    table->host->tick(1000 + limits::kSilentMs);
    raw.poll();
    EOS_REQUIRE(raw.closed);
  }
  // Ten wrong codes from one address, then even the right one is refused for a minute.
  {
    auto table = lobby(2);
    const auto wrong = helloFor("AAAAAA", "Bea");
    const auto right = helloFor(table->host->code(), "Bea");
    // Memory links all have one address; each try needs a link of its own.
    std::vector<net::MemoryLink::Pair> pairs(limits::kWrongCodes + 2);
    std::vector<net::Link *> others;
    for (auto &pair : pairs) {
      pair = net::MemoryLink::pair();
      others.push_back(pair.first.get());
    }
    net::HostSession host(
        netSetup(1, 2, false), randomBytes(7), *table->links[0].first, others, testBuild());
    EOS_REQUIRE(host.code() == table->host->code());
    const auto ask = [&](std::size_t i, const net::Hello &hello, std::uint64_t at) {
      Raw raw{*pairs[i].second};
      raw.send(hello);
      host.tick(at);
      raw.poll();
      return raw.all<net::Refused>().empty() ? std::string{} : raw.all<net::Refused>().front().text;
    };
    for (std::size_t i = 0; i < limits::kWrongCodes; ++i)
      EOS_REQUIRE(ask(i, wrong, 1000) == "Wrong code.");
    EOS_REQUIRE(ask(limits::kWrongCodes, right, 2000) == "Too many wrong codes. Wait a minute.");
    EOS_REQUIRE(ask(limits::kWrongCodes + 1, right, 1000 + limits::kRefusedMs).empty());
    std::cout << "n_rules_of_play: refused: Too many wrong codes. Wait a minute.\n";
  }
}

} // namespace

int main() {
  refusals();
  rawClient();
  changedCopy();
  takeBack();
  abuse();
  std::cout << "n_rules_of_play passed\n";
  return 0;
}
