/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "Disas.h"
#include "nlohmann/json_fwd.hpp"

RuntimeData::InstructionEvidence parseInstructionEvidence(
    const nlohmann::json &root, const RuntimeData *runData, const std::string &path);
