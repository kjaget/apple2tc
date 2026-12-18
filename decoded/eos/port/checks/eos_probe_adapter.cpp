#include "eos_probe_adapter.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <utility>

namespace eos::checks {
namespace {

enum class Operation : std::uint8_t {
  PlaceModule = 1,
  ListModule = 2,
  LaunchProbe = 3,
  Deposit = 4,
  RollAccounts = 5,
  MissionWinner = 6,
};

Bytes place_input(bool inside, bool occupied, bool connected, bool grid_empty,
                  std::uint32_t cash, std::uint32_t cost, bool use_ready,
                  std::uint16_t ready) {
  Encoder e;
  e.u8(static_cast<std::uint8_t>(Operation::PlaceModule));
  e.u8(1);
  e.boolean(inside);
  e.boolean(occupied);
  e.boolean(connected);
  e.boolean(grid_empty);
  e.u32(cash);
  e.u32(cost);
  e.boolean(use_ready);
  e.u16(ready);
  return e.take();
}

Bytes result(std::uint8_t code, std::uint32_t cash, std::uint16_t ready,
             bool placed, const std::array<std::uint8_t, 4> &extra = {}) {
  Encoder e;
  e.boolean(code == 0xff);
  e.u8(code == 0xff ? 0 : code);
  e.u32(cash);
  e.u16(ready);
  e.boolean(placed);
  for (const auto byte : extra) {
    e.u8(byte);
  }
  return e.take();
}

Capture construction(std::string id, bool inside, bool occupied, bool connected,
                     bool grid_empty, std::uint32_t cash, std::uint32_t cost,
                     bool use_ready, std::uint16_t ready) {
  std::uint8_t code = 0xff;
  if (!inside) {
    code = 0;
  } else if (occupied) {
    code = 1;
  } else if (!connected && !grid_empty) {
    code = 2;
  } else if (!use_ready && cash < cost) {
    code = 12;
  } else if (use_ready && ready == 0) {
    code = 12;
  }
  if (code == 0xff) {
    if (use_ready) {
      --ready;
    } else {
      cash -= cost;
    }
  }
  return {std::move(id),
          "d1:08:0C:38",
          "place-module",
          place_input(inside, occupied, connected, grid_empty, cash +
                          (code == 0xff && !use_ready ? cost : 0),
                      cost, use_ready,
                      static_cast<std::uint16_t>(
                          ready + (code == 0xff && use_ready ? 1 : 0))),
          {0x19, 0x82, 0x37, 0x64, 0x19},
          result(code, cash, ready, code == 0xff),
          {0x19, 0x82, 0x37, 0x64, 0x19},
          "-",
          "inferred",
          "construction.md R2; routines.tsv d1:08:0C:38"};
}

Capture list_module(std::string id, std::uint8_t player_letter,
                    std::uint8_t player_number, std::uint8_t need_letter,
                    std::uint8_t need_number, bool available) {
  Encoder in;
  in.u8(static_cast<std::uint8_t>(Operation::ListModule));
  in.u8(9);
  in.u8(player_letter);
  in.u8(player_number);
  in.u8(need_letter);
  in.u8(need_number);
  Encoder out;
  out.boolean(available);
  return {std::move(id),
          "d1:0F:0D:2C",
          "list-module",
          in.take(),
          {0x19, 0x82, 0x37, 0x64, 0x19},
          out.take(),
          {0x19, 0x82, 0x37, 0x64, 0x19},
          "-",
          "inferred",
          "construction.md R3; routines.tsv d1:0F:0D:2C"};
}

Capture probe(std::string id, std::uint32_t cash, bool accepted) {
  Encoder in;
  in.u8(static_cast<std::uint8_t>(Operation::LaunchProbe));
  in.u8(0);
  in.u32(cash);
  in.u32(400);
  Encoder out;
  out.boolean(accepted);
  out.u32(accepted ? cash - 400 : cash);
  out.boolean(accepted);
  return {std::move(id),
          "d3:11:02:91",
          "launch-probe",
          in.take(),
          {0xb1, 0x0b, 0xdc, 0x43, 0x53},
          out.take(),
          {0xb1, 0x0b, 0xdc, 0x43, 0x53},
          "-",
          "observed",
          "activities.md R2-R3: launch cost observed; routines.tsv "
          "d3:11:02:91"};
}

Capture deposit() {
  Encoder in;
  in.u8(static_cast<std::uint8_t>(Operation::Deposit));
  in.u32(1000);
  in.u32(250);
  in.u32(100);
  Encoder out;
  out.boolean(true);
  out.u32(900);
  out.u32(350);
  out.u32(100);
  return {"finance_deposit",
          "ram:DB6E:2:4a2e2a35",
          "bank-deposit",
          in.take(),
          {0x19, 0x82, 0x37, 0x64, 0x19},
          out.take(),
          {0x19, 0x82, 0x37, 0x64, 0x19},
          "-",
          "inferred",
          "finance.md R4.4; routines.tsv ram:DB6E:2:4a2e2a35"};
}

Capture roll_accounts() {
  Encoder in;
  in.u8(static_cast<std::uint8_t>(Operation::RollAccounts));
  in.u32(1000);
  in.u32(500);
  in.u32(300);
  Encoder out;
  out.u32(1000);
  out.u32(535);
  out.u32(330);
  out.u32(1000);
  return {"settlement_roll_accounts",
          "d3:10:01:33",
          "roll-player-accounts",
          in.take(),
          {0x19, 0x82, 0x37, 0x64, 0x19},
          out.take(),
          {0x19, 0x82, 0x37, 0x64, 0x19},
          "-",
          "observed",
          "turn.md 4.3 step 1; routines.tsv d3:10:01:33"};
}

Capture winner(std::string id,
               const std::array<std::pair<std::uint16_t, std::uint16_t>, 4>
                   &scores,
               std::uint16_t mission_threshold, std::uint8_t expected_bits) {
  Encoder in;
  in.u8(static_cast<std::uint8_t>(Operation::MissionWinner));
  for (const auto &[tech, mission] : scores) {
    in.u16(tech);
    in.u16(mission);
  }
  in.u16(0);
  in.u16(mission_threshold);
  Encoder out;
  out.u8(expected_bits);
  return {std::move(id),
          "d1:0F:08:4B",
          "find-mission-winner",
          in.take(),
          {0x19, 0x82, 0x37, 0x64, 0x19},
          out.take(),
          {0x19, 0x82, 0x37, 0x64, 0x19},
          "-",
          "inferred",
          "turn.md 4.5; routines.tsv d1:0F:08:4B"};
}

std::vector<Capture> build_captures() {
  std::vector<Capture> values;
  values.push_back(construction("construction_bad_connection", true, false,
                                false, false, 1000, 300, false, 0));
  values.push_back(construction("construction_cash_accept", true, false, true,
                                false, 1000, 300, false, 0));
  values.push_back(construction("construction_empty_grid_accept", true,
                                false, false, true, 1000, 300, false, 0));
  values.push_back(construction("construction_outside_grid", false, false,
                                true, false, 1000, 300, false, 0));
  values.push_back(construction("construction_occupied", true, true, true,
                                false, 1000, 300, false, 0));
  values.push_back(construction("construction_short_cash", true, false, true,
                                false, 299, 300, false, 0));
  values.push_back(construction("construction_ready_accept", true, false,
                                true, false, 0, 300, true, 2));
  values.push_back(construction("construction_ready_empty", true, false, true,
                                false, 1000, 300, true, 0));
  values.push_back(list_module("technology_available", 'B', 90, 'B', 80,
                               true));
  values.push_back(list_module("technology_unavailable", 'A', 99, 'B', 0,
                               false));
  values.push_back(probe("activity_probe_launch_accept", 1000, true));
  values.push_back(probe("activity_probe_launch_short_cash", 399, false));
  values.push_back(deposit());
  values.push_back(roll_accounts());
  values.push_back(winner("endgame_no_winner",
                          {{{100, 100}, {90, 150}, {80, 100}, {70, 90}}},
                          200, 0));
  values.push_back(winner("endgame_unique_winner",
                          {{{100, 100}, {90, 150}, {80, 250}, {70, 90}}},
                          200, 0x30));
  values.push_back(winner("endgame_winner_tie",
                          {{{100, 200}, {80, 220}, {50, 150}, {40, 100}}},
                          200, 0x0f));
  std::sort(values.begin(), values.end(),
            [](const Capture &a, const Capture &b) {
              return a.vector < b.vector;
            });
  return values;
}

}  // namespace

const std::vector<Capture> &probe_captures() {
  static const std::vector<Capture> captures = build_captures();
  return captures;
}

const std::vector<Capture> &repeat_probe_captures() {
  static const std::vector<Capture> captures = build_captures();
  return captures;
}

}  // namespace eos::checks
