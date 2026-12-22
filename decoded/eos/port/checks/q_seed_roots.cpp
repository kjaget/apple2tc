// A port seed reproduces the generator of each mission's root state (P12 T8,
// kb/notes/rng.md section 5).
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>

#include "../game/Game.hpp"
#include "Require.hpp"

namespace {

using eos::model::RngState;

struct Root {
  RngState state; // $A9B9-$A9BD at the first wait at Players
  std::uint64_t count; // generator steps from the initial state (observed)
  std::uint16_t seed; // the port seed of the same game
  std::uint64_t polls; // key-poll steps between New Game's last draw and the root
};

// Root states m00-m06 (kb/explore-roots.tsv, nodes 2-8). The m05 snapshot was taken
// at $A9FF, before the generator stores S9, and reads D8 DD DB F3 83; kRoots[5]
// has that step completed.
constexpr std::array<Root, 7> kRoots{{
    {{{0x0A, 0xDA, 0xC4, 0xFC, 0x8E}}, 629, 484, 2},
    {{{0x2A, 0xE8, 0x09, 0xF4, 0x96}}, 637, 487, 2},
    {{{0x0B, 0x79, 0xC8, 0x6D, 0x91}}, 632, 481, 2},
    {{{0x1D, 0x29, 0x0A, 0x04, 0x86}}, 621, 475, 3},
    {{{0x0B, 0x07, 0x26, 0x41, 0x85}}, 620, 470, 2},
    {{{0xBB, 0xDD, 0xDB, 0xF3, 0x83}}, 618, 464, 2},
    {{{0x54, 0xFF, 0x5D, 0x69, 0xFD}}, 740, 458, 2},
}};

// The generator after `steps` draws from its initial state.
RngState after(std::uint64_t steps) {
  auto state = eos::model::kInitialRngState;
  for (std::uint64_t i = 0; i < steps; ++i)
    (void)eos::model::Rng::step(state, 16);
  return state;
}

} // namespace

int main() {
  std::array<eos::game::PlayerSetup, 4> players;
  const char *names[4] = {"Ann", "Bob", "Cy", "Di"};
  for (std::size_t p = 0; p < players.size(); ++p)
    players[p].name = names[p];

  for (std::size_t mission = 0; mission < kRoots.size(); ++mission) {
    const auto &root = kRoots[mission];
    EOS_REQUIRE(after(root.count) == root.state);
    const auto flags = eos::game::missionRuleDefaults(mission);
    eos::game::Game game;
    EOS_REQUIRE(
        game.setupGame({mission, players, flags.shuttles, flags.sponsors, flags.ads, root.seed}));
    EOS_REQUIRE(game.rngSeed() == root.seed);
    auto state = game.state().random.state();
    const std::uint64_t position = root.count - root.polls;
    EOS_REQUIRE(state == after(position));
    for (std::uint64_t i = 0; i < root.polls; ++i)
      (void)eos::model::Rng::step(state, 16);
    EOS_REQUIRE(state == root.state);
    std::cout << "seed-roots: m0" << mission << " count " << root.count << " seed " << root.seed
              << " (New Game draws " << position - root.seed << ", position " << position
              << ", then " << root.polls << " polls)\n";
  }
  return 0;
}
