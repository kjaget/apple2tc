#include <apple2tc/a2engine.h>

#include <cstdint>
#include <cstdlib>
#include <cstring>

#include "../a2/A2HostInternal.hpp"

namespace {

static regs_t g_regs{};
static unsigned g_cycles{};
static bool g_stop_requested{};

}  // namespace

namespace eos::a2 {

void advanceAdapterCycles(unsigned cycles) {
  g_cycles += cycles;
}

}  // namespace eos::a2

std::uint8_t g_debug{};

extern "C" {

void reset_regs(void) {
  g_regs = {};
  g_cycles = 0;
}

void set_regs(regs_t regs) {
  g_regs = regs;
}

regs_t get_regs(void) {
  return g_regs;
}

unsigned get_cycles(void) {
  return g_cycles;
}

const std::uint8_t *get_ram(void) {
  return eos::a2::A2HostState::instance().ram();
}

const std::uint8_t *get_text_page(unsigned page_index) {
  return eos::a2::A2HostState::instance().textPage(page_index);
}

const std::uint8_t *get_hires_page(unsigned page_index) {
  return eos::a2::A2HostState::instance().hiresPage(page_index);
}

void ram_poke(std::uint16_t address, std::uint8_t value) {
  eos::a2::A2HostState::instance().ram()[address] = value;
}

std::uint8_t ram_peek(std::uint16_t address) {
  return eos::a2::A2HostState::instance().ram()[address];
}

std::uint16_t ram_peek16(std::uint16_t address) {
  const auto *ram = eos::a2::A2HostState::instance().ram();
  return static_cast<std::uint16_t>(
      ram[address] | (static_cast<std::uint16_t>(ram[(address + 1u) & 0xffff]) << 8));
}

void init_emulated(void) {
  eos::a2::A2HostState::instance().reset();
  g_stop_requested = false;
  reset_regs();
}

void run_emulated(unsigned run_cycles) {
  // The budget is deliberately not converted into CPU, polling, loader, or
  // delay loops. It merely lets the event-driven host yield once per request.
  (void)run_cycles;
  eos::a2::A2HostState::instance().runEvents();
}

void shutdown_emulated(void) {
  g_stop_requested = true;
}

a2_stop_reason_t engine_stop_reason(void) {
  return g_stop_requested ? A2_STOP_REQUESTED : A2_STOP_CYCLES;
}

bool engine_parse_arg(const char *) {
  return false;
}

void engine_print_help(void) {}

const char *engine_save_state(std::uint8_t **data, std::size_t *len) {
  const auto saved = eos::a2::A2HostState::instance().controller().save();
  if (!saved) {
    return "invalid controller state";
  }
  auto *copy = static_cast<std::uint8_t *>(std::malloc(saved.blob.size()));
  if (!copy && !saved.blob.empty()) {
    return "out of memory";
  }
  if (!saved.blob.empty()) {
    std::memcpy(copy, saved.blob.data(), saved.blob.size());
  }
  if (data) {
    *data = copy;
  } else {
    std::free(copy);
  }
  if (len) {
    *len = saved.blob.size();
  }
  return nullptr;
}

const char *engine_load_state(const std::uint8_t *data, std::size_t len) {
  if (!data && len) {
    return "invalid controller state";
  }
  eos::state::Blob blob;
  if (len) {
    blob.assign(data, data + len);
  }
  auto &host = eos::a2::A2HostState::instance();
  if (!host.controller().load(blob)) {
    return "invalid controller state";
  }
  host.application().syncFromGame();
  return nullptr;
}

}  // extern "C"
