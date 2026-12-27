// Coming back, missing players and network saves (P17 T9), in memory with a made-up clock: a
// connection lost at every point of a turn, stand-ins, the timer, save and load, release, a
// second connection with one token, the goodbye, and changed and shortened save files.
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "NetGame.hpp"
#include "RandomPlay.hpp"
#include "Require.hpp"

namespace {

using namespace eos::checks;
namespace net = eos::net;
using eos::state::Blob;
using Status = net::ClientSession::Status;
using Progress = net::SeatProgress;

constexpr unsigned kQuarters = 6;
constexpr unsigned kMoves = 8; // per seat and quarter
constexpr const char *kNoSeat = "No open seat.";

// Any number of memory links as one link of the host, so that a person can connect again.
class Doors final : public net::Link {
public:
  std::unique_ptr<net::MemoryLink> dial() {
    auto pair = net::MemoryLink::pair();
    ends_.push_back(std::move(pair.first));
    return std::move(pair.second);
  }
  void poll(std::vector<net::LinkEvent> &events) override {
    for (std::size_t i = 0; i < ends_.size(); ++i) {
      std::vector<net::LinkEvent> one;
      ends_[i]->poll(one);
      for (auto &event : one) {
        event.id = static_cast<net::ConnId>(i + 1);
        events.push_back(std::move(event));
      }
    }
  }
  void send(net::ConnId id, const net::Bytes &frame) override {
    ends_.at(id - 1)->send(net::MemoryLink::kConnection, frame);
  }
  void close(net::ConnId id) override {
    ends_.at(id - 1)->close(net::MemoryLink::kConnection);
  }

private:
  std::vector<std::unique_ptr<net::MemoryLink>> ends_;
};

struct Player {
  std::unique_ptr<net::MemoryLink> link;
  std::unique_ptr<net::ClientSession> session;
  net::Token token{};
};

// A host (seat 0 is its player) and the people of the other seats.
struct Table {
  std::size_t people;
  net::MemoryLink::Pair own = net::MemoryLink::pair();
  Doors doors;
  std::unique_ptr<net::HostSession> host;
  std::array<Player, 4> players;
  std::uint64_t now{1000};

  Table(std::size_t count, unsigned seed) : people(count) {
    host = std::make_unique<net::HostSession>(
        netSetup(seed, count, true),
        randomBytes(seed),
        *own.first,
        std::vector<net::Link *>{&doors},
        testBuild());
  }
  Table(const net::NetSave &save, std::size_t count, unsigned seed) : people(count) {
    host = std::make_unique<net::HostSession>(
        save, randomBytes(seed), *own.first, std::vector<net::Link *>{&doors}, testBuild());
  }

  net::ClientSession &client(std::size_t p) {
    return *players[p].session;
  }
  net::ClientSession &connect(std::size_t p, net::Token token = {}, const std::string &name = {}) {
    Player &player = players[p];
    player.session.reset();
    player.link = p == 0 ? std::move(own.second) : doors.dial();
    player.session = std::make_unique<net::ClientSession>(
        *player.link,
        host->code(),
        name.empty() ? "Person " + std::to_string(p + 1) : name,
        testBuild(),
        token);
    pump();
    if (player.session->status() == Status::kJoined)
      player.token = player.session->token();
    return *player.session;
  }
  // The connection is lost: the session is gone, the token is what the person still has.
  void lose(std::size_t p) {
    players[p].link->close(net::MemoryLink::kConnection);
    players[p].session.reset();
    pump();
    EOS_REQUIRE(host->roster().seats[p].presence == net::Presence::kAway);
  }
  void tickAll() {
    for (auto &player : players) {
      if (player.session)
        player.session->tick(now);
    }
    host->tick(now);
    for (auto &player : players) {
      if (player.session)
        player.session->tick(now);
    }
  }
  void pump() {
    for (int i = 0; i < 4; ++i) {
      ++now;
      tickAll();
    }
  }
  // Time passes, one second at a tick, so that nobody falls silent.
  void advance(std::uint64_t to) {
    while (now < to) {
      now = now + 1000 < to ? now + 1000 : to;
      tickAll();
    }
  }
  Progress progress(std::size_t p) const {
    return host->roster().seats[p].progress;
  }
  unsigned quarter() const {
    return host->game().state().quarter;
  }
};

// The client's copy is the seat's view of the host's state.
bool hasCopy(const Table &table, const net::ClientSession &client) {
  return saved(client.game().state()) ==
      saved(net::seatView(table.host->game().state(), client.seat()));
}

using Moves = std::array<std::vector<net::Move>, 4>;

// The host's game, played offline: the seats' moves in order, then Next Quarter.
struct Offline {
  Controller game;

  explicit Offline(const Blob &start) {
    EOS_REQUIRE(static_cast<bool>(game.load(start)));
  }
  void settle(Moves &moves, std::uint8_t standIns) {
    for (std::size_t p = 0; p < moves.size(); ++p) {
      for (const auto &move : moves[p]) {
        const auto command = net::commandOf(move, game.game().state(), p);
        EOS_REQUIRE(command && game.process(*command));
      }
      moves[p].clear();
    }
    EOS_REQUIRE(game.process(Command{NextQuarter{standIns}}));
  }
  Blob blob() const {
    return saved(game.game().state());
  }
};

// Moves `from` to `to` of a seat's quarter: the same for the same state.
void play(Table &table, std::size_t p, unsigned from, unsigned to, Moves *moves = nullptr) {
  auto &client = table.client(p);
  for (unsigned k = from; k < to; ++k) {
    std::seed_seq seed{table.quarter(), static_cast<unsigned>(p), k};
    std::mt19937 random(seed);
    for (unsigned attempt = 0;; ++attempt) {
      EOS_REQUIRE(attempt < 3000);
      const Command command = randomCommand(random, client.game().state(), p, true);
      const auto move = net::moveOf(command, client.game().state());
      if (!client.apply(command).accepted)
        continue;
      EOS_REQUIRE(move);
      if (moves)
        (*moves)[p].push_back(*move);
      break;
    }
  }
  table.pump();
}

void end(Table &table, std::size_t p) {
  EOS_REQUIRE(table.client(p).endQuarter());
  table.pump();
}

// Everybody joins and the game starts from a state with money and stations.
void begin(Table &table, unsigned seed) {
  for (std::size_t p = 0; p < table.people; ++p)
    EOS_REQUIRE(table.connect(p).status() == Status::kJoined);
  EOS_REQUIRE(table.host->start());
  table.pump();
  Controller rich;
  EOS_REQUIRE(static_cast<bool>(rich.load(saved(table.host->game().state()))));
  edit(rich, seed);
  EOS_REQUIRE(table.host->replaceStart(saved(rich.game().state())));
  table.pump();
}

void clean(const Table &table) {
  EOS_REQUIRE(table.host->refusedAtSettle() == 0 && table.host->differences() == 0);
}

enum class Point { kBefore, kBetween, kAfter, kEnded };

struct Loss {
  std::size_t seat;
  unsigned quarter;
  Point point;
  unsigned back; // the quarter of the return; `quarter`: at once
};

using Counts = std::array<std::array<unsigned, 4>, kQuarters>;

unsigned cut(Point point) {
  return point == Point::kBefore ? 0 : point == Point::kBetween ? kMoves / 2 : kMoves;
}

// The game of seed `seed` in which each seat makes counts[quarter][seat] moves.
std::vector<Blob> run(unsigned seed, const Counts &counts, const std::vector<Loss> &losses) {
  Table table(3, seed);
  begin(table, seed);
  std::vector<Blob> states;
  std::array<bool, 4> away{};
  for (unsigned q = 0; q < kQuarters; ++q) {
    if (table.host->game().phase() == Phase::kMissionEnd)
      break;
    const unsigned quarter = table.quarter();
    for (const Loss &loss : losses) {
      if (away[loss.seat] && loss.back == q) {
        away[loss.seat] = false;
        auto &back = table.connect(loss.seat, table.players[loss.seat].token);
        EOS_REQUIRE(back.status() == Status::kJoined && back.seat() == loss.seat);
        EOS_REQUIRE(back.takeTurnStart() == net::TurnWhy::kCatchingUp && !back.ended());
        EOS_REQUIRE(hasCopy(table, back));
      }
    }
    // Seats 1, 2, then 0: the host's player ends last, so the quarter waits for them.
    for (const std::size_t p : {std::size_t{1}, std::size_t{2}, std::size_t{0}}) {
      if (away[p]) {
        EOS_REQUIRE(table.host->endFor(p));
        table.pump();
        continue;
      }
      const Loss *loss = nullptr;
      for (const Loss &one : losses) {
        if (one.seat == p && one.quarter == q)
          loss = &one;
      }
      const unsigned wanted = counts[q][p];
      if (!loss) {
        play(table, p, 0, wanted);
        end(table, p);
        continue;
      }
      const unsigned before = loss->point == Point::kEnded ? wanted : cut(loss->point);
      play(table, p, 0, before);
      if (loss->point == Point::kEnded)
        end(table, p);
      const auto copy = saved(table.client(p).game().state());
      const auto token = table.players[p].token;
      table.lose(p);
      EOS_REQUIRE(table.quarter() == quarter);
      if (loss->back != q) {
        away[p] = true;
        if (loss->point != Point::kEnded) {
          EOS_REQUIRE(table.host->endFor(p));
          table.pump();
        }
        EOS_REQUIRE(
            table.progress(p) ==
            (loss->point == Point::kEnded ? Progress::kEnded : Progress::kEndedByHost));
        continue;
      }
      auto &back = table.connect(p, token);
      EOS_REQUIRE(back.status() == Status::kJoined && back.seat() == p && back.token() == token);
      EOS_REQUIRE(back.takeTurnStart() == net::TurnWhy::kCatchingUp);
      EOS_REQUIRE(back.ended() == (loss->point == Point::kEnded));
      EOS_REQUIRE(saved(back.game().state()) == copy);
      if (loss->point != Point::kEnded) {
        play(table, p, before, wanted);
        end(table, p);
      }
    }
    EOS_REQUIRE(table.host->game().state().quarter == quarter + 1);
    states.push_back(saved(table.host->game().state()));
  }
  clean(table);
  return states;
}

void comingBack() {
  std::size_t games = 0;
  std::size_t quarters = 0;
  const Point points[] = {Point::kBefore, Point::kBetween, Point::kAfter, Point::kEnded};
  for (unsigned seed = 0; seed < 3; ++seed) {
    for (const Point point : points) {
      for (const unsigned later : {0U, 1U, 2U}) {
        const Loss loss{1 + seed % 2, 1, point, 1 + later};
        Counts counts{};
        for (auto &quarter : counts)
          quarter = {kMoves, kMoves, kMoves, kMoves};
        // What the seat does while it is away.
        if (later > 0) {
          if (point != Point::kEnded)
            counts[1][loss.seat] = cut(point);
          for (unsigned q = 2; q < 1 + later; ++q)
            counts[q][loss.seat] = 0;
        }
        const auto without = run(seed, counts, {});
        EOS_REQUIRE(run(seed, counts, {loss}) == without);
        ++games;
        quarters += without.size();
      }
    }
  }
  std::cout << "n_return: coming back: " << games << " games, " << quarters
            << " quarters equal to the game without the loss\n";
}

// Seat 1 is away for `length` quarters with a computer in its place, then returns.
void standInFor(unsigned seed, unsigned length, unsigned &computerPlayed) {
  Table table(2, seed);
  begin(table, seed);
  Offline offline(saved(table.host->game().state()));
  Moves moves;
  play(table, 0, 0, 3, &moves);
  play(table, 1, 0, 3, &moves);
  const auto token = table.players[1].token;
  table.lose(1);
  EOS_REQUIRE(!table.host->standIn(0) && !table.host->standIn(2) && !table.host->waitFor(1));
  EOS_REQUIRE(table.host->standIn(1) && !table.host->standIn(1));
  table.pump();
  for (unsigned q = 0; q < length; ++q) {
    if (table.host->game().phase() == Phase::kMissionEnd)
      return;
    EOS_REQUIRE(table.progress(1) == Progress::kComputerStands);
    if (q > 0)
      play(table, 0, 0, 3, &moves);
    Offline alone(offline.blob());
    Moves copy = moves;
    alone.settle(copy, 0);
    end(table, 0);
    offline.settle(moves, 2);
    EOS_REQUIRE(saved(table.host->game().state()) == offline.blob());
    computerPlayed += alone.blob() != offline.blob() ? 1 : 0;
  }
  if (table.host->game().phase() == Phase::kMissionEnd)
    return;
  auto &back = table.connect(1, token);
  EOS_REQUIRE(back.status() == Status::kJoined && !back.ended() && hasCopy(table, back));
  EOS_REQUIRE(table.progress(1) == Progress::kPlaying);
  play(table, 0, 0, 3, &moves);
  play(table, 1, 0, 3, &moves);
  end(table, 0);
  end(table, 1);
  offline.settle(moves, 0);
  EOS_REQUIRE(saved(table.host->game().state()) == offline.blob());
  clean(table);
}

void decisions() {
  unsigned computerPlayed = 0;
  for (unsigned seed = 0; seed < 4; ++seed) {
    standInFor(seed, 1, computerPlayed);
    standInFor(seed, 3, computerPlayed);
  }
  EOS_REQUIRE(computerPlayed > 0);
  std::cout << "n_return: stand-ins: one and three quarters equal to the offline game, "
            << computerPlayed << " quarters in which the computer changed it\n";

  Table table(3, 1);
  begin(table, 1);
  const unsigned quarter = table.quarter();
  auto &second = table.client(1);
  play(table, 1, 0, 2);
  // Ended by the host while connected: the seat learns it and may take it back.
  EOS_REQUIRE(table.host->endFor(1) && !table.host->endFor(1));
  table.pump();
  EOS_REQUIRE(second.ended() && table.progress(1) == Progress::kEndedByHost);
  EOS_REQUIRE(second.takeBack());
  table.pump();
  EOS_REQUIRE(!second.ended() && table.progress(1) == Progress::kPlaying);
  // The same for a stand-in.
  EOS_REQUIRE(table.host->standIn(1));
  table.pump();
  EOS_REQUIRE(second.ended() && second.takeBack());
  table.pump();
  EOS_REQUIRE(table.progress(1) == Progress::kPlaying);
  // And the host waits again.
  EOS_REQUIRE(table.host->standIn(1) && table.host->waitFor(1));
  table.pump();
  EOS_REQUIRE(!second.ended() && table.progress(1) == Progress::kPlaying);
  EOS_REQUIRE(table.host->endFor(1) && table.host->waitFor(1));
  table.pump();
  EOS_REQUIRE(!second.ended());
  play(table, 1, 2, 4);
  // An end of the person's own stays: through a lost connection and through a stand-in.
  end(table, 1);
  EOS_REQUIRE(!table.host->waitFor(1));
  const auto token = table.players[1].token;
  table.lose(1);
  EOS_REQUIRE(table.host->standIn(1));
  EOS_REQUIRE(table.connect(1, token).ended());
  EOS_REQUIRE(table.progress(1) == Progress::kEnded && table.quarter() == quarter);
  // The last decision settles at once.
  end(table, 0);
  EOS_REQUIRE(table.quarter() == quarter && table.host->endFor(2));
  table.pump();
  EOS_REQUIRE(table.quarter() == quarter + 1);
  clean(table);
  std::cout << "n_return: end for a seat, computer for a seat, wait again and take back\n";
}

void timer() {
  Table table(2, 2);
  EOS_REQUIRE(table.host->roster().secondsLeft == 65535);
  table.host->setTimer(2);
  begin(table, 2);
  Offline offline(saved(table.host->game().state()));
  Moves moves;
  play(table, 0, 0, 3, &moves);
  play(table, 1, 0, 2, &moves);
  const unsigned quarter = table.quarter();
  // The turn began at the replaceStart of begin(), a few milliseconds ago.
  const std::uint16_t left = table.host->roster().secondsLeft;
  EOS_REQUIRE(left == 120);
  const std::uint64_t at = table.now;
  table.advance(at + 60000);
  EOS_REQUIRE(table.host->roster().secondsLeft == 60);
  EOS_REQUIRE(table.client(1).roster()->secondsLeft == 60);
  table.advance(at + 119900);
  EOS_REQUIRE(table.quarter() == quarter);
  table.advance(at + 120000);
  EOS_REQUIRE(table.quarter() == quarter + 1);
  offline.settle(moves, 0);
  EOS_REQUIRE(saved(table.host->game().state()) == offline.blob());
  table.pump();
  // In full with the next turn.
  EOS_REQUIRE(table.client(1).roster()->secondsLeft == 120);
  EOS_REQUIRE(table.client(1).takeTurnStart() == net::TurnWhy::kNextQuarter);

  table.host->setTimer(0);
  table.advance(table.now + 600000);
  EOS_REQUIRE(table.quarter() == quarter + 1 && table.host->roster().secondsLeft == 65535);
  EOS_REQUIRE(table.client(1).status() == Status::kJoined);
  clean(table);
  std::cout << "n_return: timer: 2 minutes end the quarter with the moves so far, 0 never does\n";
}

// A game of three with one seat ended, one stood in and the host's player in the middle.
void midQuarter(Table &table) {
  begin(table, 4);
  play(table, 0, 0, kMoves);
  end(table, 0);
  play(table, 1, 0, 3);
  play(table, 2, 0, 3);
  end(table, 2);
  end(table, 1);
  for (std::size_t p = 0; p < 3; ++p)
    play(table, p, 0, 3);
  end(table, 1);
  play(table, 2, 3, 5);
  table.lose(2);
  EOS_REQUIRE(table.host->standIn(2));
  table.pump();
}

// Everybody plays on for three quarters.
std::vector<Blob> playOn(Table &table) {
  std::vector<Blob> states;
  play(table, 0, 3, kMoves);
  play(table, 2, 5, kMoves);
  end(table, 2);
  end(table, 0);
  for (unsigned q = 0; q < 3; ++q) {
    if (q > 0) {
      for (std::size_t p = 0; p < 3; ++p) {
        play(table, p, 0, kMoves);
        end(table, p);
      }
    }
    states.push_back(saved(table.host->game().state()));
  }
  clean(table);
  return states;
}

net::Bytes saveAndLoad() {
  Table through(3, 4);
  through.host->setTimer(10);
  midQuarter(through);

  Table first(3, 4);
  first.host->setTimer(10);
  midQuarter(first);
  const auto save = first.host->save();
  EOS_REQUIRE(save);
  const net::Bytes file = net::writeNetSave(*save);
  const auto read = net::readNetSave(file);
  EOS_REQUIRE(read && net::writeNetSave(*read) == file);
  EOS_REQUIRE(read->timerMinutes == 10 && read->quartersSettled == 1);

  Table loaded(*read, 3, 99);
  EOS_REQUIRE(loaded.host->code() != first.host->code());
  EOS_REQUIRE(loaded.host->gameId() == first.host->gameId());
  EOS_REQUIRE(loaded.host->roster().phase == net::RosterPhase::kLobby);
  EOS_REQUIRE(loaded.progress(1) == Progress::kEnded);
  EOS_REQUIRE(loaded.progress(2) == Progress::kComputerStands);
  EOS_REQUIRE(loaded.host->roster().seats[2].presence == net::Presence::kAway);
  const auto again = loaded.host->save();
  EOS_REQUIRE(again && net::writeNetSave(*again) == file);
  EOS_REQUIRE(!loaded.host->endFor(1) && !loaded.host->replaceStart(read->start));

  // A kept seat is for its token only.
  EOS_REQUIRE(loaded.connect(3).closedText() == kNoSeat);
  EOS_REQUIRE(loaded.connect(0).seat() == 0);
  for (std::size_t p = 1; p < 3; ++p) {
    auto &back = loaded.connect(p, first.players[p].token);
    EOS_REQUIRE(back.status() == Status::kJoined && back.seat() == p && !back.hasTurn());
  }
  EOS_REQUIRE(loaded.progress(2) == Progress::kPlaying);
  // A lost connection in this lobby keeps the seat.
  loaded.lose(1);
  EOS_REQUIRE(loaded.connect(3).closedText() == kNoSeat);
  EOS_REQUIRE(loaded.connect(1, first.players[1].token).seat() == 1);
  EOS_REQUIRE(loaded.host->start());
  loaded.pump();
  EOS_REQUIRE(loaded.host->roster().secondsLeft == 600);
  EOS_REQUIRE(loaded.client(1).ended() && !loaded.client(2).ended());

  through.connect(2, through.players[2].token);
  EOS_REQUIRE(playOn(loaded) == playOn(through));
  std::cout << "n_return: a save of " << file.size()
            << " bytes, loaded: the game ends equal to the one that ran through\n";

  // Loaded again: a released seat goes to somebody else.
  Table part(*read, 3, 100);
  part.connect(0);
  EOS_REQUIRE(part.host->release(1) && !part.host->release(1));
  auto &stranger = part.connect(1, {}, "Zed");
  EOS_REQUIRE(stranger.status() == Status::kJoined && stranger.seat() == 1);
  EOS_REQUIRE(part.host->roster().seats[1].name == "Person 2");
  EOS_REQUIRE(part.host->start());
  part.pump();
  EOS_REQUIRE(part.progress(2) == Progress::kComputerStands && part.client(1).ended());

  // A saved game starts also with a released seat: a computer plays there until somebody joins.
  Table few(*read, 3, 100);
  few.connect(0);
  EOS_REQUIRE(few.host->release(1) && few.host->start());
  few.pump();
  EOS_REQUIRE(few.host->standIn(1) && few.progress(1) == Progress::kComputerStands);
  auto &late = few.connect(1, {}, "Zed");
  EOS_REQUIRE(late.status() == Status::kJoined && late.seat() == 1);
  return file;
}

void seats() {
  Table table(3, 5);
  begin(table, 5);
  play(table, 1, 0, 4);
  const auto copy = saved(table.client(1).game().state());
  const auto token = table.players[1].token;

  // A second connection with the token takes the seat; the older one is closed.
  auto older = std::move(table.players[1]);
  auto &newer = table.connect(1, token);
  older.session->tick(table.now);
  EOS_REQUIRE(older.session->status() == Status::kClosed);
  EOS_REQUIRE(older.session->closedText() == "Another connection has taken your seat.");
  EOS_REQUIRE(newer.status() == Status::kJoined && newer.seat() == 1);
  EOS_REQUIRE(saved(newer.game().state()) == copy);
  EOS_REQUIRE(table.host->roster().seats[1].presence == net::Presence::kHere);

  // Another program has no token: the name in the game gives the seat, only while nobody is there.
  EOS_REQUIRE(table.connect(3, {}, "Person 2").closedText() == kNoSeat);
  table.lose(1);
  EOS_REQUIRE(table.connect(3, {}, "Zed").closedText() == kNoSeat);
  auto &elsewhere = table.connect(1, {}, "person 2");
  EOS_REQUIRE(elsewhere.status() == Status::kJoined && elsewhere.seat() == 1);
  EOS_REQUIRE(elsewhere.token() != token && saved(elsewhere.game().state()) == copy);
  EOS_REQUIRE(table.host->roster().seats[1].name == "Person 2");

  // Release: open for anybody with the code, with the moves and the name in the game.
  EOS_REQUIRE(!table.host->release(0) && !table.host->release(3));
  EOS_REQUIRE(table.host->release(1));
  table.pump();
  EOS_REQUIRE(table.client(1).closedText() == "The host has released your seat.");
  EOS_REQUIRE(table.host->roster().seats[1].presence == net::Presence::kOpen);
  auto &taker = table.connect(1, {}, "Zed");
  EOS_REQUIRE(taker.status() == Status::kJoined && taker.seat() == 1 && taker.token() != token);
  EOS_REQUIRE(saved(taker.game().state()) == copy);
  EOS_REQUIRE(table.host->roster().seats[1].name == "Person 2");
  // The old token is worth nothing now.
  EOS_REQUIRE(table.connect(3, token).closedText() == kNoSeat);

  // Goodbye.
  table.host->close("The host has ended the game.");
  table.pump();
  for (std::size_t p = 1; p < 3; ++p) {
    EOS_REQUIRE(table.client(p).status() == Status::kClosed);
    EOS_REQUIRE(table.client(p).closedText() == "The host has ended the game.");
  }
  EOS_REQUIRE(table.client(0).status() == Status::kJoined);
  EOS_REQUIRE(table.connect(2, table.players[2].token).status() == Status::kClosed);
  std::cout << "n_return: second connection, release and goodbye\n";
}

struct Tally {
  std::size_t accepted{};
  std::size_t refused{};
  std::uint64_t digest{1469598103934665603ULL}; // FNV-1a over the accepted files
};

void check(const net::Bytes &file, Tally &tally) {
  const auto save = net::readNetSave(file);
  if (!save) {
    ++tally.refused;
    return;
  }
  ++tally.accepted;
  for (const std::uint8_t byte : file) {
    tally.digest ^= byte;
    tally.digest *= 1099511628211ULL;
  }
  EOS_REQUIRE(net::writeNetSave(*save) == file);
  Table table(*save, 3, 7);
  table.tickAll();
  EOS_REQUIRE(table.host->save());
}

Tally randomFiles(const net::Bytes &file) {
  std::mt19937 random(20261225U);
  Tally tally;
  for (std::size_t n = 0; n < 20000; ++n) {
    net::Bytes changed = file;
    if (random() % 8 == 0) {
      changed.resize(random() % file.size());
    } else {
      const std::size_t changes = 1 + random() % 8;
      for (std::size_t k = 0; k < changes; ++k) {
        // Half of them in the head and in the moves at the end, where the file's own fields are.
        const std::size_t where = random() % 4 == 0 ? random() % 128
            : random() % 3 == 0                     ? changed.size() - 1 - random() % 64
                                                    : random() % changed.size();
        const std::uint32_t kind = random() % 8;
        if (kind == 0)
          changed.erase(changed.begin() + static_cast<std::ptrdiff_t>(where));
        else if (kind == 1)
          changed.insert(
              changed.begin() + static_cast<std::ptrdiff_t>(where),
              static_cast<std::uint8_t>(random()));
        else
          changed[where] = static_cast<std::uint8_t>(random());
      }
    }
    check(changed, tally);
  }
  return tally;
}

void hostileFiles(const net::Bytes &file) {
  Tally shortened;
  for (std::size_t length = 0; length < file.size(); ++length)
    check(net::Bytes(file.begin(), file.begin() + static_cast<std::ptrdiff_t>(length)), shortened);
  EOS_REQUIRE(shortened.accepted == 0);
  net::Bytes longer = file;
  longer.push_back(0);
  EOS_REQUIRE(!net::readNetSave(longer));
  const Tally first = randomFiles(file);
  const Tally second = randomFiles(file);
  EOS_REQUIRE(first.accepted == second.accepted && first.digest == second.digest);
  std::cout << "n_return: save files: " << shortened.refused << " shortened forms refused; "
            << first.accepted + first.refused << " changed, " << first.accepted << " accepted, "
            << first.refused << " refused, accepted set digest " << std::hex << first.digest
            << std::dec << ", no fault\n";
}

} // namespace

int main() {
  comingBack();
  decisions();
  timer();
  const net::Bytes file = saveAndLoad();
  seats();
  hostileFiles(file);
  std::cout << "n_return passed\n";
  return 0;
}
