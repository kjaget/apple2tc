#pragma once

#include "vector_codec.h"

#include <string>
#include <vector>

namespace eos::checks {

struct Capture {
  std::string vector;
  std::string routine;
  std::string operation;
  Bytes inputs;
  RngState rng_before{};
  Bytes outputs;
  RngState rng_after{};
  std::string scenes = "-";
  std::string confidence = "inferred";
  std::string evidence;
};

const std::vector<Capture> &probe_captures();
const std::vector<Capture> &repeat_probe_captures();

}  // namespace eos::checks
