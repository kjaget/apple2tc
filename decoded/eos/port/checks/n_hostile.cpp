// Bad peers (P17 T11). A game of three people (and a computer): the host's player, one honest
// guest and a third seat that a scripted peer has. The peer sends messages in wrong phases and
// orders, the host's messages, changed recordings of a real session, more than the limits allow,
// and nothing at all. After each attack the other two finish their quarter, and the state is that
// of the start with the accepted moves alone. Then a hostile host: a client is given changed
// states and moves, and plays on what it accepts. Last, changed save files are played on.
// Fixed seeds; prints the same text twice.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <optional>
#include <random>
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
using eos::model::Megacredits;
using eos::state::Blob;
using net::Bytes;
using Status = net::ClientSession::Status;
using Progress = net::SeatProgress;

constexpr std::size_t kSeat = 2; // the attacker's

Bytes frameOf(const net::Message &message) {
  return net::encodeFrame(static_cast<std::uint8_t>(net::typeOf(message)), net::encode(message));
}

// One end of a memory link that sends what it is told to.
struct Peer {
  std::unique_ptr<net::MemoryLink> link;
  std::vector<net::Message> got{};
  bool closed{};
  std::uint32_t epoch{}; // of the last TurnStart
  std::uint32_t number{};

  void poll() {
    std::vector<net::LinkEvent> events;
    link->poll(events);
    for (const auto &event : events) {
      if (event.kind == net::LinkEvent::Kind::kClosed)
        closed = true;
      if (event.kind != net::LinkEvent::Kind::kFrame)
        continue;
      const auto frame = net::unframe(event.frame, limits::kHostFrame);
      EOS_REQUIRE(frame);
      const auto message = net::decode(frame->type, frame->content);
      EOS_REQUIRE(message);
      if (const auto *turn = std::get_if<net::TurnStart>(&*message)) {
        epoch = turn->epoch;
        number = 0;
      }
      got.push_back(*message);
    }
  }
  void raw(const Bytes &bytes) {
    link->send(net::MemoryLink::kConnection, bytes);
  }
  void send(const net::Message &message) {
    raw(frameOf(message));
  }
  void move(const net::Move &move) {
    send(net::Command{epoch, ++number, move});
  }
  template <typename T>
  std::size_t count() const {
    return static_cast<std::size_t>(std::count_if(got.begin(), got.end(), [](const auto &message) {
      return std::holds_alternative<T>(message);
    }));
  }
  template <typename T>
  T last() const {
    for (auto it = got.rbegin(); it != got.rend(); ++it) {
      if (const auto *one = std::get_if<T>(&*it))
        return *one;
    }
    EOS_REQUIRE(!"the message was received");
    return T{};
  }
};

// A client's end that keeps what was sent: a recorded session.
class Recorder final : public net::Link {
public:
  explicit Recorder(std::unique_ptr<net::MemoryLink> link) : link_(std::move(link)) {}
  void poll(std::vector<net::LinkEvent> &events) override {
    link_->poll(events);
  }
  void send(net::ConnId id, const Bytes &frame) override {
    sent.push_back(frame);
    link_->send(id, frame);
  }
  void close(net::ConnId id) override {
    link_->close(id);
  }
  std::vector<Bytes> sent;

private:
  std::unique_ptr<net::MemoryLink> link_;
};

// Memory links dialled when wanted, all through one link of the host.
class Doors final : public net::Link {
public:
  std::unique_ptr<net::MemoryLink> dial() {
    auto pair = net::MemoryLink::pair();
    ends_.push_back(std::move(pair.first));
    return std::move(pair.second);
  }
  void poll(std::vector<net::LinkEvent> &events) override {
    for (std::size_t i = 0; i < ends_.size(); ++i) {
      std::vector<net::LinkEvent> mine;
      ends_[i]->poll(mine);
      for (auto &event : mine) {
        event.id = static_cast<net::ConnId>(i + 1);
        events.push_back(std::move(event));
      }
    }
  }
  void send(net::ConnId id, const Bytes &frame) override {
    ends_.at(id - 1)->send(net::MemoryLink::kConnection, frame);
  }
  void close(net::ConnId id) override {
    ends_.at(id - 1)->close(net::MemoryLink::kConnection);
  }

private:
  std::vector<std::unique_ptr<net::MemoryLink>> ends_;
};

struct Table {
  net::MemoryLink::Pair local{net::MemoryLink::pair()};
  net::MemoryLink::Pair guest{net::MemoryLink::pair()};
  Doors doors;
  std::unique_ptr<net::HostSession> host;
  std::vector<std::unique_ptr<net::ClientSession>> honest;
  std::uint64_t now{1000};
  std::mt19937 random;

  explicit Table(unsigned seed) : random(seed) {
    host = std::make_unique<net::HostSession>(
        netSetup(seed, 3, seed % 2 == 0),
        randomBytes(seed),
        *local.first,
        std::vector<net::Link *>{guest.first.get(), &doors},
        testBuild());
    join(*local.second, "Ann");
    join(*guest.second, "Bea");
  }
  void join(net::Link &link, const char *name) {
    honest.push_back(std::make_unique<net::ClientSession>(link, host->code(), name, testBuild()));
    pump();
  }
  void tick(std::uint64_t step = 1) {
    now += step;
    for (auto &client : honest)
      client->tick(now);
    host->tick(now);
    for (auto &client : honest)
      client->tick(now);
  }
  void pump() {
    for (int i = 0; i < 4; ++i)
      tick();
  }
  // Time passes in steps that the honest ones live through.
  void wait(std::uint64_t ms) {
    for (std::uint64_t at = 0; at < ms; at += 1000)
      tick(std::min<std::uint64_t>(1000, ms - at));
  }
  // Starts, with money and stations for everybody.
  void start() {
    EOS_REQUIRE(host->start());
    pump();
    Controller rich;
    EOS_REQUIRE(static_cast<bool>(rich.load(saved(host->game().state()))));
    edit(rich, 3);
    EOS_REQUIRE(host->replaceStart(saved(rich.game().state())));
    pump();
  }
  // A new connection that says nothing yet.
  Peer dial() {
    return Peer{doors.dial()};
  }
  net::Hello hello(const net::Token &token = {}) const {
    const auto build = testBuild();
    net::Hello hello;
    hello.header = {net::kMagic, net::kProtocol, build.version, build.fingerprint};
    hello.code = host->code();
    hello.name = "Mallory";
    hello.token = token;
    return hello;
  }
  // The attacker's connection, joined.
  Peer attacker(const net::Token &token = {}) {
    Peer peer = dial();
    peer.send(hello(token));
    pump();
    peer.poll();
    EOS_REQUIRE(peer.count<net::Welcome>() == 1 && peer.last<net::Welcome>().seat == kSeat);
    return peer;
  }
  void step(Peer &peer, std::uint64_t ms = 1) {
    peer.got.clear();
    tick(ms);
    tick();
    peer.poll();
  }
  Progress progress() const {
    return host->roster().seats[kSeat].progress;
  }
  std::vector<net::Move> movesOf(std::size_t seat) const {
    const auto save = host->save();
    EOS_REQUIRE(save);
    return save->seats[seat].moves;
  }
};

std::vector<Bytes> wireOf(const std::vector<net::Move> &moves) {
  std::vector<Bytes> result;
  for (const auto &move : moves) {
    net::Writer out;
    net::writeMove(out, move);
    result.push_back(out.take());
  }
  return result;
}

// Up to `wanted` accepted commands of an honest client; returns their wire forms.
std::vector<Bytes> honestPlay(Table &table, std::size_t who, unsigned wanted) {
  auto &client = *table.honest[who];
  std::vector<net::Move> made;
  for (unsigned n = 0; n < 500 && made.size() < wanted; ++n) {
    const auto command = randomCommand(
        table.random, client.game().state(), client.seat(), client.game().state().play.shuttles);
    const auto move = net::moveOf(command, client.game().state());
    if (move && client.apply(command).accepted)
      made.push_back(*move);
  }
  table.pump();
  return wireOf(made);
}

std::size_t quartersFinished = 0;

// The attack is over: the two honest ones play and end, the host ends the third seat, and the
// quarter is the start with the moves the host accepted and nothing else.
void finish(Table &table, std::size_t differences = 0) {
  if (table.host->game().phase() != eos::game::Phase::kPlayerTurn)
    return;
  const unsigned quarter = table.host->game().state().quarter;
  std::vector<std::vector<Bytes>> mine;
  for (std::size_t who = 0; who < 2; ++who) {
    EOS_REQUIRE(table.honest[who]->status() == Status::kJoined);
    mine.push_back(wireOf(table.movesOf(who)));
    for (auto &move : honestPlay(table, who, 3))
      mine.back().push_back(std::move(move));
  }
  const auto save = table.host->save();
  EOS_REQUIRE(save);
  // The save reads back only when every move of every seat plays on the seat's view.
  EOS_REQUIRE(net::readNetSave(net::writeNetSave(*save)));
  Controller expected;
  EOS_REQUIRE(static_cast<bool>(expected.load(save->start)));
  NextQuarter next;
  for (std::size_t p = 0; p < save->seats.size(); ++p) {
    for (const auto &move : save->seats[p].moves) {
      const auto command = net::commandOf(move, expected.game().state(), p);
      EOS_REQUIRE(command && expected.process(*command));
    }
    if (save->seats[p].standIn)
      next.standIns = static_cast<std::uint8_t>(next.standIns | (1U << p));
  }
  EOS_REQUIRE(wireOf(save->seats[0].moves) == mine[0]);
  EOS_REQUIRE(wireOf(save->seats[1].moves) == mine[1]);
  EOS_REQUIRE(expected.process(Command{next}));

  (void)table.host->endFor(kSeat); // false when the seat has ended
  EOS_REQUIRE(table.progress() != Progress::kPlaying);
  for (auto &client : table.honest)
    EOS_REQUIRE(client->endQuarter());
  table.pump();
  EOS_REQUIRE(table.host->game().state().quarter == quarter + 1);
  EOS_REQUIRE(saved(table.host->game().state()) == saved(expected.game().state()));
  if (table.host->game().phase() == eos::game::Phase::kPlayerTurn) {
    for (auto &client : table.honest) {
      EOS_REQUIRE(
          saved(client->game().state()) ==
          saved(net::seatView(table.host->game().state(), client->seat())));
    }
  }
  EOS_REQUIRE(table.host->refusedAtSettle() == 0);
  EOS_REQUIRE(table.host->differences() == differences);
  ++quartersFinished;
}

Command deposit(std::uint32_t ticks) {
  return Bank{
      kSeat, eos::game::finance::BankOperation::kDeposit, Megacredits::from_ticks_unchecked(ticks)};
}

net::Move moveFor(const Command &command) {
  net::Move move;
  move.command = command;
  return move;
}

void wrongPhasesAndOrders() {
  Table table(1);
  const auto deposit1 = moveFor(deposit(100));
  // Before the Hello, everything but a Hello closes the connection.
  for (const net::Message &early : std::vector<net::Message>{
           net::Command{0, 1, deposit1},
           net::EndQuarter{0, 0, 0},
           net::TakeBack{0},
           net::Ping{1},
           net::Pong{1},
           net::Leave{}}) {
    Peer peer = table.dial();
    peer.send(early);
    table.step(peer);
    EOS_REQUIRE(peer.closed && peer.got.empty());
  }
  // In the lobby the messages of a game are ignored.
  Peer peer = table.attacker();
  peer.send(net::Command{0, 1, deposit1});
  peer.send(net::EndQuarter{0, 0, 0});
  peer.send(net::TakeBack{0});
  peer.send(net::Pong{9});
  table.step(peer);
  EOS_REQUIRE(!peer.closed && peer.got.empty() && table.progress() == Progress::kPlaying);
  // A second Hello closes; in the lobby that opens the seat.
  peer.send(table.hello());
  table.step(peer);
  EOS_REQUIRE(peer.closed);
  EOS_REQUIRE(table.host->roster().seats[kSeat].presence == net::Presence::kOpen);
  peer = table.attacker();
  const net::Token token = peer.last<net::Welcome>().token;
  table.start();
  peer.poll();

  // Ends and take-backs that do not apply, old and future epochs: ignored.
  const std::uint32_t epoch = peer.epoch;
  peer.send(net::TakeBack{epoch});
  peer.send(net::EndQuarter{epoch + 1, 0, 0});
  peer.send(net::EndQuarter{epoch - 1, 0, 0});
  peer.send(net::Command{epoch + 1, 1, deposit1});
  peer.send(net::Command{epoch - 1, 1, deposit1});
  table.step(peer);
  EOS_REQUIRE(peer.got.empty() && table.progress() == Progress::kPlaying);
  EOS_REQUIRE(table.movesOf(kSeat).empty());
  // A number that was used, and numbers below the last.
  peer.send(net::Command{epoch, 0xFFFFFFFFU, deposit1});
  peer.send(net::Command{epoch, 0xFFFFFFFFU, deposit1});
  peer.send(net::Command{epoch, 1, deposit1});
  table.step(peer);
  EOS_REQUIRE(peer.got.empty() && table.movesOf(kSeat).size() == 1);
  // Ended twice, taken back twice.
  peer.send(net::EndQuarter{epoch, 1, 0}); // a wrong CRC: counted, and the end holds
  peer.send(net::EndQuarter{epoch, 1, 0});
  table.step(peer);
  EOS_REQUIRE(table.progress() == Progress::kEnded && table.host->differences() == 1);
  peer.send(net::TakeBack{epoch});
  peer.send(net::TakeBack{epoch});
  table.step(peer);
  EOS_REQUIRE(table.progress() == Progress::kPlaying);
  finish(table, 1);
  // What was sent in the last quarter counts for nothing in this one.
  table.step(peer);
  peer.send(net::Command{epoch, 2, deposit1});
  peer.send(net::EndQuarter{epoch, 0, 0});
  table.step(peer);
  EOS_REQUIRE(table.movesOf(kSeat).empty() && table.progress() == Progress::kPlaying);
  // Command number 0 is no message.
  peer.send(net::Command{peer.epoch, 0, deposit1});
  table.step(peer);
  EOS_REQUIRE(peer.closed);
  peer = table.attacker(token);
  finish(table, 1);
  std::cout << "n_hostile: wrong phases and orders: ignored or closed\n";
}

void wrongSide() {
  Table table(2);
  Peer peer = table.attacker();
  const net::Token token = peer.last<net::Welcome>().token;
  table.start();
  peer.poll();
  peer.move(moveFor(deposit(100)));
  table.step(peer);
  const auto moves = wireOf(table.movesOf(kSeat));
  EOS_REQUIRE(moves.size() == 1);

  net::TurnStart turn;
  turn.epoch = peer.epoch;
  turn.state = {1, 2, 3};
  std::vector<Bytes> bad{
      frameOf(net::Refused{"x"}),
      frameOf(net::Welcome{0, {}, {}}),
      frameOf(table.host->roster()),
      frameOf(turn),
      frameOf(net::MoveRefused{peer.epoch, 1, "x"}),
      frameOf(net::Bye{"x"}),
      frameOf(net::Leave{})};
  for (const std::uint8_t type : {0, 8, 15, 22, 32, 47, 64, 79, 255})
    bad.push_back(net::encodeFrame(type, {0, 0, 0, 0}));
  for (const Bytes &frame : bad) {
    peer.raw(frame);
    table.step(peer);
    EOS_REQUIRE(peer.closed);
    EOS_REQUIRE(table.host->roster().seats[kSeat].presence == net::Presence::kAway);
    EOS_REQUIRE(wireOf(table.movesOf(kSeat)) == moves);
    table.wait(1000);
    peer = table.attacker(token);
  }
  finish(table);
  std::cout << "n_hostile: " << bad.size() << " messages of the wrong side or type: closed\n";

  // The same to a client: what only a client sends closes it.
  const std::vector<net::Message> fromClient{
      table.hello(),
      net::Command{1, 1, moveFor(deposit(1))},
      net::EndQuarter{1, 0, 0},
      net::TakeBack{1},
      net::Leave{}};
  for (const auto &message : fromClient) {
    for (const bool joined : {false, true}) {
      auto pair = net::MemoryLink::pair();
      net::ClientSession client(*pair.second, "AAAAAA", "Ann", testBuild());
      client.tick(1);
      if (joined)
        net::sendMessage(*pair.first, 1, net::Welcome{1, {}, {}});
      net::sendMessage(*pair.first, 1, message);
      client.tick(2);
      EOS_REQUIRE(client.status() == Status::kClosed && !client.hasTurn());
    }
  }
  std::cout << "n_hostile: a client closes on a client's messages\n";
}

// A move with values anywhere the wire allows, mostly small ones, on the seat's own stations.
std::optional<net::Move> wildMove(std::mt19937 &random, const GameState &state) {
  Bytes bytes{static_cast<std::uint8_t>(1 + random() % 20)};
  for (int i = 0; i < 16; ++i) {
    const auto kind = random() % 8;
    bytes.push_back(static_cast<std::uint8_t>(
        kind == 0      ? random()
            : kind < 4 ? random() % 40
            : kind < 6 ? random() % 4
                       : random() % 2));
  }
  // The shortest prefix that is a whole move.
  for (std::size_t length = 1; length <= bytes.size(); ++length) {
    const Bytes part(bytes.begin(), bytes.begin() + static_cast<std::ptrdiff_t>(length));
    net::Reader in(part);
    auto move = net::readMove(in);
    if (!move || !in.complete())
      continue;
    std::vector<std::uint16_t> own;
    for (const auto &station : state.stations) {
      if (station.owner == kSeat)
        own.push_back(station.id.value());
    }
    if (!own.empty() && random() % 16 != 0)
      move->station = own[random() % own.size()];
    return move;
  }
  return std::nullopt;
}

void wildMoves() {
  std::size_t sent = 0;
  std::size_t accepted = 0;
  for (unsigned seed = 3; seed < 9; ++seed) {
    Table table(seed);
    Peer peer = table.attacker();
    table.start();
    peer.poll();
    for (unsigned quarter = 0; quarter < 3; ++quarter) {
      if (table.host->game().phase() != eos::game::Phase::kPlayerTurn)
        break;
      for (unsigned n = 0; n < 1500; ++n) {
        const auto view = net::seatView(table.host->game().state(), kSeat);
        // Half of them as a player would make them, half anywhere the wire allows.
        std::optional<net::Move> move;
        if (n % 2 == 0)
          move = wildMove(table.random, view);
        else
          move = net::moveOf(randomCommand(table.random, view, kSeat, view.play.shuttles), view);
        if (!move)
          continue;
        peer.move(*move);
        ++sent;
        table.step(peer, 20); // 50 a second
        EOS_REQUIRE(!peer.closed);
      }
      accepted += table.movesOf(kSeat).size();
      finish(table);
      table.step(peer);
    }
  }
  EOS_REQUIRE(accepted > 100);
  std::cout << "n_hostile: " << sent << " random moves, " << accepted << " accepted\n";
}

// A session of the third seat as a ClientSession sends it.
std::vector<Bytes> record(unsigned seed) {
  Table table(seed);
  Recorder link(table.doors.dial());
  net::ClientSession client(link, table.host->code(), "Cy", testBuild());
  const auto pump = [&] {
    for (int i = 0; i < 4; ++i) {
      client.tick(table.now);
      table.tick();
    }
    client.tick(table.now);
  };
  pump();
  table.start();
  pump();
  std::mt19937 random(seed + 1000);
  const auto play = [&](unsigned wanted) {
    unsigned made = 0;
    for (unsigned n = 0; n < 500 && made < wanted; ++n) {
      const auto command =
          randomCommand(random, client.game().state(), kSeat, client.game().state().play.shuttles);
      made += client.apply(command).accepted ? 1 : 0;
    }
    pump();
  };
  play(5);
  EOS_REQUIRE(client.endQuarter());
  pump();
  EOS_REQUIRE(client.takeBack());
  pump();
  play(5);
  table.wait(limits::kPingMs);
  pump();
  EOS_REQUIRE(client.endQuarter());
  pump();
  EOS_REQUIRE(table.host->differences() == 0);
  return link.sent;
}

void change(std::mt19937 &random, std::vector<Bytes> &frames) {
  const std::size_t changes = 1 + random() % 4;
  for (std::size_t k = 0; k < changes && !frames.empty(); ++k) {
    const std::size_t at = random() % frames.size();
    Bytes &frame = frames[at];
    switch (random() % 8) {
    case 0:
      frames.erase(frames.begin() + static_cast<std::ptrdiff_t>(at));
      break;
    case 1: {
      const Bytes copy = frame;
      frames.insert(frames.begin() + static_cast<std::ptrdiff_t>(random() % frames.size()), copy);
      break;
    }
    case 2:
      std::swap(frame, frames[random() % frames.size()]);
      break;
    case 3:
      frame.resize(random() % (frame.size() + 1));
      break;
    case 4:
      frame.push_back(static_cast<std::uint8_t>(random()));
      break;
    default: // a byte, most often of the content
      if (!frame.empty()) {
        const std::size_t where = random() % 4 != 0 && frame.size() > 5
            ? 5 + random() % (frame.size() - 5)
            : random() % frame.size();
        frame[where] = static_cast<std::uint8_t>(
            random() % 2 == 0 ? random() : frame[where] ^ (1U << (random() % 8)));
      }
      break;
    }
  }
}

void changedSessions() {
  constexpr unsigned kRecordings = 5;
  constexpr unsigned kSessions = 100;
  std::mt19937 random(20261225U);
  std::vector<std::vector<Bytes>> recordings;
  for (unsigned r = 0; r < kRecordings; ++r)
    recordings.push_back(record(11 + r));
  std::size_t closed = 0;
  std::size_t moves = 0;
  std::size_t differences = 0;
  for (unsigned s = 0; s < kSessions; ++s) {
    const unsigned r = s % kRecordings;
    auto frames = recordings[r];
    change(random, frames);
    Table table(11 + r);
    Peer peer = table.dial();
    bool started = false;
    for (std::size_t i = 0; i < frames.size(); ++i) {
      peer.raw(frames[i]);
      table.tick();
      // The recording started the game after the Hello.
      if (!started && i == 0) {
        table.pump();
        if (!table.host->start()) {
          // The Hello was changed: the seat is open, and somebody else takes it.
          peer = table.attacker();
          frames.erase(frames.begin());
          i = static_cast<std::size_t>(-1);
          EOS_REQUIRE(table.host->start());
        }
        started = true;
        table.pump();
        Controller rich;
        EOS_REQUIRE(static_cast<bool>(rich.load(saved(table.host->game().state()))));
        edit(rich, 3);
        EOS_REQUIRE(table.host->replaceStart(saved(rich.game().state())));
        table.pump();
      }
    }
    table.pump();
    peer.poll();
    closed += peer.closed ? 1 : 0;
    if (table.host->game().phase() != eos::game::Phase::kPlayerTurn)
      continue;
    moves += table.movesOf(kSeat).size();
    differences += table.host->differences();
    finish(table, table.host->differences());
  }
  std::cout << "n_hostile: " << kSessions << " changed sessions: " << closed << " closed, " << moves
            << " moves accepted, " << differences << " changed CRCs\n";
}

void tooMany() {
  Table table(20);
  Peer peer = table.attacker();
  table.start();
  peer.poll();
  // Gifts are what grows the state most: 1000 are taken, the 1001st is refused.
  net::Move gift;
  gift.command = TradeCash{kSeat, 1, Megacredits::from_ticks_unchecked(1)};
  for (std::uint32_t i = 0; i < limits::kMovesPerQuarter; ++i) {
    peer.move(gift);
    table.step(peer, 20);
    EOS_REQUIRE(peer.count<net::MoveRefused>() == 0); // the host's Ping may come
  }
  peer.move(gift);
  table.step(peer, 20);
  EOS_REQUIRE(peer.last<net::MoveRefused>().text == "Too many moves this quarter.");
  EOS_REQUIRE(peer.last<net::TurnStart>().moves.size() == limits::kMovesPerQuarter);
  EOS_REQUIRE(table.host->game().state().gifts.empty());
  EOS_REQUIRE(table.movesOf(kSeat).size() == limits::kMovesPerQuarter);
  finish(table);
  std::cout << "n_hostile: move 1001 refused\n";
}

void floods() {
  Table table(21);
  Peer peer = table.attacker();
  const net::Token token = peer.last<net::Welcome>().token;
  table.start();
  peer.poll();
  // More frames at once than can be saved up.
  table.wait(10000);
  for (std::uint32_t i = 0; i <= limits::kFrameBurst; ++i)
    peer.send(net::Ping{i});
  table.step(peer);
  EOS_REQUIRE(peer.closed && peer.count<net::Pong>() == limits::kFrameBurst);
  finish(table);
  // A frame above the limit, and lengths that no frame has.
  for (const Bytes &bytes : std::vector<Bytes>{
           net::encodeFrame(2, Bytes(limits::kClientFrame, 0)),
           {0, 0, 0, 0},
           {0xFF, 0xFF, 0xFF, 0xFF, 2}}) {
    peer = table.attacker(token);
    peer.raw(bytes);
    table.step(peer);
    EOS_REQUIRE(peer.closed);
  }
  // Refused moves from a peer that never reads: each brings the state back, until 2 MB wait.
  peer = table.attacker(token);
  net::Move refused;
  refused.command = deposit(0xFFFFFFFFU);
  std::uint32_t epoch = peer.epoch;
  unsigned tries = 0;
  for (; tries < 1000 && table.host->roster().seats[kSeat].presence == net::Presence::kHere;
       ++tries) {
    peer.send(net::Command{epoch++, 1, refused}); // the host's epoch grows with each refusal
    table.tick(20);
  }
  EOS_REQUIRE(tries > 1 && tries < 1000);
  peer.poll();
  EOS_REQUIRE(peer.closed);
  finish(table);
  // The same to a client: above the host's limit.
  for (const Bytes &bytes : std::vector<Bytes>{
           net::encodeFrame(19, Bytes(limits::kHostFrame, 0)), {0xFF, 0xFF, 0xFF, 0xFF, 19}}) {
    auto pair = net::MemoryLink::pair();
    net::ClientSession client(*pair.second, "AAAAAA", "Ann", testBuild());
    client.tick(1);
    pair.first->send(1, bytes);
    client.tick(2);
    EOS_REQUIRE(client.status() == Status::kClosed);
  }
  std::cout << "n_hostile: floods: closed\n";
}

void connectionsAndSilence() {
  Table table(22);
  Peer peer = table.attacker();
  const net::Token token = peer.last<net::Welcome>().token;
  table.start();
  peer.poll();
  // Three are connected: 13 more that say nothing fill the host, and the 17th is closed.
  std::vector<Peer> silent;
  for (std::size_t i = 3; i < limits::kConnectionsPerHost; ++i)
    silent.push_back(table.dial());
  Peer extra = table.dial();
  table.pump();
  extra.poll();
  EOS_REQUIRE(extra.closed);
  for (auto &one : silent) {
    one.poll();
    EOS_REQUIRE(!one.closed);
  }
  table.wait(limits::kHelloMs);
  for (auto &one : silent) {
    one.poll();
    EOS_REQUIRE(one.closed);
  }
  // A peer that says nothing for 45 s.
  table.wait(limits::kSilentMs);
  table.step(peer);
  EOS_REQUIRE(table.host->roster().seats[kSeat].presence == net::Presence::kAway);
  finish(table);

  // Wrong codes until the pause: the right code too is then refused, and nobody who is in notices.
  for (std::uint32_t i = 0; i <= limits::kWrongCodes; ++i) {
    Peer guess = table.dial();
    auto hello = table.hello(token);
    if (i < limits::kWrongCodes)
      hello.code = "AAAAAA";
    guess.send(hello);
    table.step(guess);
    EOS_REQUIRE(guess.closed && guess.count<net::Welcome>() == 0);
    EOS_REQUIRE(
        guess.last<net::Refused>().text ==
        (i < limits::kWrongCodes ? "Wrong code." : "Too many wrong codes. Wait a minute."));
  }
  finish(table);
  table.wait(limits::kRefusedMs);
  peer = table.attacker(token);
  finish(table);
  std::cout << "n_hostile: 17 connections, silence and wrong codes: closed or refused\n";
}

// A client in front of a host that lies.
struct LyingHost {
  net::MemoryLink::Pair pair{net::MemoryLink::pair()};
  net::ClientSession client{*pair.second, "AAAAAA", "Ann", testBuild()};
  std::uint64_t now{1};

  explicit LyingHost(std::uint8_t seat) {
    client.tick(now);
    send(net::Welcome{seat, {}, {}});
    client.tick(++now);
  }
  void send(const net::Message &message) {
    net::sendMessage(*pair.first, 1, message);
  }
  void deliver(const net::Message &message) {
    send(message);
    client.tick(++now);
  }
};

// Whatever the client accepted, it plays on it.
void playOn(LyingHost &lie, std::mt19937 &random) {
  auto &client = lie.client;
  for (unsigned n = 0; n < 60; ++n) {
    const auto &state = client.game().state();
    (void)client.apply(randomCommand(random, state, client.seat(), state.play.shuttles));
  }
  if (client.endQuarter())
    EOS_REQUIRE(client.takeBack());
}

void hostileHost() {
  // Real turns to start from: the views of two games, with their moves.
  std::vector<net::TurnStart> turns;
  for (const unsigned seed : {30U, 31U}) {
    Table table(seed);
    Peer peer = table.attacker();
    table.start();
    peer.poll();
    for (unsigned quarter = 0; quarter < 2; ++quarter) {
      for (unsigned n = 0; n < 40; ++n) {
        const auto view = net::seatView(table.host->game().state(), kSeat);
        if (const auto move =
                net::moveOf(randomCommand(table.random, view, kSeat, view.play.shuttles), view)) {
          peer.move(*move);
          table.step(peer, 20);
        }
      }
      // A rejoin brings the turn with the moves.
      peer = table.attacker(table.host->save()->seats[kSeat].token);
      turns.push_back(peer.last<net::TurnStart>());
      EOS_REQUIRE(!turns.back().moves.empty());
      finish(table);
      table.step(peer);
    }
  }

  std::mt19937 random(20261226U);
  std::size_t read = 0;
  std::size_t closed = 0;
  constexpr unsigned kStates = 6000;
  for (unsigned n = 0; n < kStates; ++n) {
    net::TurnStart turn = turns[n % turns.size()];
    if (n % 4 == 3) {
      // Changed moves, on the true state.
      for (std::size_t k = 0; k < 1 + random() % 4; ++k) {
        if (const auto move = wildMove(random, eos::state::GameState{}))
          turn.moves[random() % turn.moves.size()] = *move;
      }
    } else {
      const std::size_t changes = 1 + random() % 6;
      for (std::size_t k = 0; k < changes; ++k) {
        const std::size_t at = random() % turn.state.size();
        turn.state[at] = static_cast<std::uint8_t>(
            random() % 3 == 0 ? random() : turn.state[at] ^ (1U << (random() % 8)));
      }
    }
    LyingHost lie(kSeat);
    lie.deliver(turn);
    if (lie.client.status() == Status::kClosed) {
      EOS_REQUIRE(!lie.client.hasTurn());
      ++closed;
      continue;
    }
    ++read;
    playOn(lie, random);
  }
  EOS_REQUIRE(read > 0 && closed > 0);
  std::cout << "n_hostile: " << kStates << " changed turns: " << read << " accepted and played on, "
            << closed << " closed the connection\n";

  // More moves than a quarter can have.
  net::TurnStart many = turns.front();
  many.moves.assign(limits::kMovesPerQuarter + 1, moveFor(deposit(1)));
  EOS_REQUIRE(!net::decode(19, net::encode(many)));
  many.moves.pop_back();
  EOS_REQUIRE(net::decode(19, net::encode(many)));
  // A move that does not play, a turn before the Welcome, a second seat.
  net::TurnStart unplayable = turns.front();
  unplayable.moves.assign(1, moveFor(deposit(0xFFFFFFFFU)));
  LyingHost lie(kSeat);
  lie.deliver(unplayable);
  EOS_REQUIRE(lie.client.status() == Status::kClosed && !lie.client.hasTurn());
  auto pair = net::MemoryLink::pair();
  net::ClientSession early(*pair.second, "AAAAAA", "Ann", testBuild());
  early.tick(1);
  net::sendMessage(*pair.first, 1, turns.front());
  early.tick(2);
  EOS_REQUIRE(early.status() == Status::kClosed && !early.hasTurn());
  LyingHost moved(kSeat);
  moved.deliver(turns.front());
  moved.deliver(net::Welcome{0, {}, {}});
  playOn(moved, random);
  // Silence.
  LyingHost silent(1);
  silent.client.tick(silent.now + limits::kSilentMs);
  EOS_REQUIRE(silent.client.status() == Status::kClosed);
  std::cout << "n_hostile: 1001 moves, unplayable moves and silence of a host: closed\n";
}

// Save files that were changed and still read: a lobby from each is started and played on.
void changedSaves() {
  std::vector<Bytes> files;
  for (const unsigned seed : {40U, 41U}) {
    Table table(seed);
    Peer peer = table.attacker();
    table.start();
    (void)honestPlay(table, 0, 6);
    (void)honestPlay(table, 1, 6);
    files.push_back(net::writeNetSave(*table.host->save()));
  }
  std::mt19937 random(20261227U);
  std::size_t accepted = 0;
  for (unsigned n = 0; n < 6000; ++n) {
    Bytes file = files[n % files.size()];
    for (std::size_t k = 0; k < 1 + random() % 4; ++k) {
      const std::size_t at = random() % file.size();
      file[at] = static_cast<std::uint8_t>(
          random() % 3 == 0 ? random() : file[at] ^ (1U << (random() % 8)));
    }
    const auto save = net::readNetSave(file);
    if (!save)
      continue;
    ++accepted;
    if (accepted % 4 != 0)
      continue;
    auto local = net::MemoryLink::pair();
    net::HostSession host(*save, randomBytes(n), *local.first, {}, testBuild());
    net::ClientSession client(*local.second, host.code(), "Ann", testBuild());
    std::uint64_t now = 1;
    const auto pump = [&] {
      for (int i = 0; i < 4; ++i) {
        client.tick(++now);
        host.tick(now);
      }
      client.tick(now);
    };
    pump();
    EOS_REQUIRE(host.start());
    pump();
    for (std::size_t p = 1; p < 4; ++p)
      (void)host.standIn(p);
    (void)client.endQuarter();
    pump();
    (void)host.save();
  }
  EOS_REQUIRE(accepted > 0);
  std::cout << "n_hostile: 6000 changed save files: " << accepted
            << " accepted, every fourth played on\n";
}

} // namespace

int main() {
  wrongPhasesAndOrders();
  wrongSide();
  wildMoves();
  changedSessions();
  tooMany();
  floods();
  connectionsAndSilence();
  hostileHost();
  changedSaves();
  std::cout << "n_hostile: no fault; " << quartersFinished
            << " quarters finished by the other two as without the refused messages\n";
  return 0;
}
