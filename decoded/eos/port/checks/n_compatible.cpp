// Whether this build still plays with the others of its protocol number (net/Messages.hpp).
//
// checks/vectors/protocol.bin was written by the first build of the number: one of each message,
// and turns of a guest, each a state, the moves tried on it with what the game said to them, and
// the checksum of the state after them. A build that gives anything else cannot sit at one table
// with that one: raise kProtocol, and record the file again with `eos-n_compatible --record`.
// What only the host works out (the settlement, prices, computer players), what the screens show
// and all texts may change without that.
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <iterator>
#include <random>
#include <string>
#include <vector>

#include "../game/Controller.hpp"
#include "../net/Messages.hpp"
#include "../net/SeatView.hpp"
#include "NetGame.hpp"
#include "NetSamples.hpp"
#include "RandomPlay.hpp"
#include "Require.hpp"

namespace {

using namespace eos::checks;
namespace net = eos::net;
using net::Bytes;

constexpr const char *kFile = EOS_VECTORS "/protocol.bin";
constexpr unsigned kTurns = 7; // one of each mission
constexpr unsigned kTries = 1500; // moves a turn; most are refused
constexpr std::size_t kSeat = 0;

struct Try {
  Bytes move;
  bool accepted{};
};

Bytes stateOf(const Controller &game) {
  return saved(net::seatView(game.game().state(), kSeat));
}

// Plays the tries on the state as a guest's program does. Returns the checksum of the end.
std::uint32_t play(const Bytes &state, std::vector<Try> &tries, bool record) {
  Controller game;
  EOS_REQUIRE(static_cast<bool>(game.load(state)));
  for (std::size_t i = 0; i < tries.size(); ++i) {
    net::Reader in(tries[i].move);
    const auto move = net::readMove(in);
    EOS_REQUIRE(move && in.complete());
    const auto command = net::commandOf(*move, game.game().state(), kSeat);
    const bool accepted = command && static_cast<bool>(game.process(*command));
    if (record)
      tries[i].accepted = accepted;
    else if (accepted != tries[i].accepted) {
      std::cerr << "move " << i << " (command " << move->command.index() << ") is now "
                << (accepted ? "accepted" : "refused") << '\n';
      EOS_REQUIRE(!"a move has another answer than in the first build of this protocol number");
    }
  }
  return net::crc32(saved(game.game().state()));
}

void record() {
  net::Writer out;
  out.u16(net::kProtocol);
  const auto messages = net_samples::sampleMessages(net_samples::sampleMoves());
  out.u16(static_cast<std::uint16_t>(messages.size()));
  for (const auto &message : messages)
    out.blob(net::encode(message));
  out.u16(kTurns);
  for (unsigned turn = 0; turn < kTurns; ++turn) {
    Controller game;
    EOS_REQUIRE(game.process(Command{netSetup(turn, 2, true)}));
    edit(game, turn + 1);
    std::mt19937 random(turn + 100);
    for (int quarter = 0; quarter < 3; ++quarter) {
      randomPlay(game, random, 0, 20);
      randomPlay(game, random, 1, 20);
      EOS_REQUIRE(game.process(Command{NextQuarter{}}));
    }
    const Bytes state = stateOf(game);
    // Drawn on a copy that goes along, so that later moves build on earlier ones.
    Controller along;
    EOS_REQUIRE(static_cast<bool>(along.load(state)));
    std::vector<Try> tries;
    for (unsigned n = 0; n < kTries; ++n) {
      const auto command = randomCommand(random, along.game().state(), kSeat, true);
      const auto move = net::moveOf(command, along.game().state());
      if (!move)
        continue;
      net::Writer bytes;
      net::writeMove(bytes, *move);
      tries.push_back({bytes.take(), false});
      (void)along.process(command);
    }
    const std::uint32_t end = play(state, tries, true);
    out.blob(state);
    out.u16(static_cast<std::uint16_t>(tries.size()));
    for (const Try &one : tries) {
      out.blob(one.move);
      out.boolean(one.accepted);
    }
    out.u32(end);
  }
  std::ofstream file(kFile, std::ios::binary | std::ios::trunc);
  file.write(
      reinterpret_cast<const char *>(out.bytes().data()),
      static_cast<std::streamsize>(out.bytes().size()));
  EOS_REQUIRE(static_cast<bool>(file.flush()));
  std::cout << "recorded " << out.bytes().size() << " bytes for protocol " << net::kProtocol
            << '\n';
}

void compare() {
  std::ifstream file(kFile, std::ios::binary);
  EOS_REQUIRE(static_cast<bool>(file));
  const Bytes data{std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
  net::Reader in(data);
  if (in.u16() != net::kProtocol) {
    std::cerr << "kProtocol is new: record its moves with eos-n_compatible --record\n";
    EOS_REQUIRE(!"protocol.bin is of another protocol number");
  }
  const auto messages = net_samples::sampleMessages(net_samples::sampleMoves());
  EOS_REQUIRE(in.u16() == messages.size());
  for (const auto &message : messages) {
    const Bytes was = in.blob(net::limits::kHostFrame);
    EOS_REQUIRE(net::encode(message) == was); // the messages have changed: raise kProtocol
    EOS_REQUIRE(net::decode(static_cast<std::uint8_t>(net::typeOf(message)), was).has_value());
  }
  unsigned tried = 0, accepted = 0;
  const unsigned turns = in.u16();
  for (unsigned turn = 0; turn < turns; ++turn) {
    const Bytes state = in.blob(net::limits::kHostFrame);
    std::vector<Try> tries(in.u16());
    for (Try &one : tries) {
      one.move = in.blob(net::limits::kHostFrame);
      one.accepted = in.boolean();
      accepted += one.accepted ? 1U : 0U;
    }
    tried += static_cast<unsigned>(tries.size());
    const std::uint32_t end = in.u32();
    EOS_REQUIRE(in.ok());
    // Another state after the same moves: raise kProtocol.
    EOS_REQUIRE(play(state, tries, false) == end);
  }
  EOS_REQUIRE(in.complete() && turns == kTurns && accepted > 300);
  std::cout << "protocol " << net::kProtocol << ": " << messages.size() << " messages, " << turns
            << " turns, " << tried << " moves, " << accepted << " accepted, all as recorded\n";
}

} // namespace

int main(int argc, char **argv) {
  if (argc > 1 && std::strcmp(argv[1], "--record") == 0)
    record();
  else
    compare();
  return 0;
}
