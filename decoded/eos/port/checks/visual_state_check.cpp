#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>

#include "../a2/A2HostInternal.hpp"
#include "../ports/Presenter.hpp"
#include "../ports/Scene.hpp"

extern "C" void init_emulated();

namespace {

struct Sentinel {
  const char* name;
  std::uint64_t text;
  std::uint64_t hires;
};

std::uint64_t hash(const std::uint8_t* bytes, std::size_t size,
                   std::uint64_t value = UINT64_C(14695981039346656037)) {
  for (std::size_t i = 0; i < size; ++i) {
    value ^= bytes[i];
    value *= UINT64_C(1099511628211);
  }
  return value;
}

Sentinel sample(const char* name) {
  const auto& host = eos::a2::A2HostState::instance();
  auto text = hash(host.textPage(0), 0x0400);
  text = hash(host.textPage(1), 0x0400, text);
  auto hires = hash(host.hiresPage(0), 0x2000);
  hires = hash(host.hiresPage(1), 0x2000, hires);
  return {name, text, hires};
}

void show(eos::ports::Scene scene, const char* title) {
  eos::a2::presentScene(
      eos::ports::ShowScene{scene, std::string{title}});
}

std::array<Sentinel, 4> capture() {
  init_emulated();
  const auto boot = sample("boot");
  show(eos::ports::Scene::kTitle, "start");
  const auto title = sample("title");
  show(eos::ports::Scene::kPlayerTurn, "television-question");
  const auto display_question = sample("display-question");
  show(eos::ports::Scene::kPlayerTurn, "Players");
  const auto players_main = sample("Players/Main");
  return {boot, title, display_question, players_main};
}

}  // namespace

int main(int argc, char** argv) {
  const auto observed = capture();
  if (argc > 1 && std::strcmp(argv[1], "--print-sentinels") == 0) {
    for (const auto& value : observed) {
      std::cout << value.name << " text=0x" << std::hex << value.text
                << " hires=0x" << value.hires << '\n';
    }
    return 0;
  }

  // Golden values are recorded once from the T1 renderer and T4/T5 semantic
  // screen names. Assertions compare against these constants, never against a
  // hash generated from the current binary at assertion time.
  constexpr std::array<Sentinel, 4> expected{{
      {"boot", UINT64_C(0xf8c8d4024c37cd9), UINT64_C(0x9c1bda7f8c872325)},
      {"title", UINT64_C(0x7ac2f85b2e20d835), UINT64_C(0x9c1bda7f8c872325)},
      {"display-question", UINT64_C(0xd8bd48971806c325),
       UINT64_C(0x9c1bda7f8c872325)},
      {"Players/Main", UINT64_C(0xd8bd48971806c325),
       UINT64_C(0x9c1bda7f8c872325)},
  }};
  for (std::size_t i = 0; i < expected.size(); ++i) {
    assert(std::strcmp(observed[i].name, expected[i].name) == 0);
    assert(observed[i].text == expected[i].text);
    assert(observed[i].hires == expected[i].hires);
  }
  const auto repeated = capture();
  for (std::size_t i = 0; i < expected.size(); ++i) {
    assert(repeated[i].text == observed[i].text);
    assert(repeated[i].hires == observed[i].hires);
  }
  std::cout << "visual sentinels passed: boot, title, display question, Players/Main\n";
}
