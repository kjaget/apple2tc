// A host and its clients in one process, over memory links, with a made-up clock: shared by
// n_session.cpp and n_rules_of_play.cpp.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "../net/ClientSession.hpp"
#include "../net/HostSession.hpp"
#include "../net/SeatView.hpp"
#include "../net/wire/MemoryLink.hpp"
#include "Require.hpp"

namespace eos::checks {

inline net::RandomBytes randomBytes(unsigned seed) {
  auto random = std::make_shared<std::mt19937>(seed);
  return [random](std::uint8_t *data, std::size_t size) {
    for (std::size_t i = 0; i < size; ++i)
      data[i] = static_cast<std::uint8_t>((*random)() & 0xFFU);
  };
}

inline net::BuildInfo testBuild() {
  return {"0.2", {1, 2, 3, 4, 5, 6, 7, 8}};
}

// A game with Rebalanced for `people` in the first slots and computers in the others.
inline game::SetupGame netSetup(unsigned seed, std::size_t people, bool shuttles) {
  game::SetupGame setup;
  setup.rebalanced = true;
  setup.ownTechnologySpread = true;
  setup.shuttles = shuttles;
  setup.sponsors = true;
  setup.ads = true;
  setup.seed = static_cast<std::uint16_t>(seed);
  setup.mission = seed % 7;
  for (std::size_t p = 0; p < setup.players.size(); ++p) {
    auto &player = setup.players[p];
    player.name = "Seat " + std::to_string(p + 1);
    player.kind = p < people ? game::PlayerKind::kHuman : game::PlayerKind::kComputer;
    player.level = static_cast<game::ComputerLevel>(p < people ? 0 : (seed + p) % 3);
  }
  return setup;
}

struct NetGame {
  static constexpr std::size_t kLinks = 4;

  // links[i].first is the host's end. Link 0 is the host player's.
  std::array<net::MemoryLink::Pair, kLinks> links;
  std::unique_ptr<net::HostSession> host;
  std::vector<std::unique_ptr<net::ClientSession>> clients;
  std::uint64_t now{1000};

  NetGame(const game::SetupGame &setup, unsigned seed) {
    for (auto &link : links)
      link = net::MemoryLink::pair();
    host = std::make_unique<net::HostSession>(
        setup,
        randomBytes(seed),
        *links[0].first,
        std::vector<net::Link *>{links[1].first.get(), links[2].first.get(), links[3].first.get()},
        testBuild());
  }

  // A client on link i, which is the i-th in `clients`.
  net::ClientSession &join(const std::string &name) {
    const std::size_t i = clients.size();
    clients.push_back(
        std::make_unique<net::ClientSession>(*links.at(i).second, host->code(), name, testBuild()));
    pump();
    return *clients.back();
  }

  // Ticks everybody until nothing is on the way.
  void pump(std::uint64_t step = 1) {
    for (int i = 0; i < 4; ++i) {
      now += step;
      for (auto &client : clients)
        client->tick(now);
      host->tick(now);
    }
    for (auto &client : clients)
      client->tick(now);
  }
};

inline state::Blob saved(const state::GameState &state) {
  const auto result = state::save(state);
  EOS_REQUIRE(static_cast<bool>(result));
  return result.blob;
}

// The client's copy is the seat's view of the host's state.
inline bool hasView(const NetGame &table, const net::ClientSession &client) {
  return saved(client.game().state()) ==
      saved(net::seatView(table.host->game().state(), client.seat()));
}

} // namespace eos::checks
