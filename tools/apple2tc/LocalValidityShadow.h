/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include "SemanticBody.h"

#include <cstdio>

void emitLocalValidityShadow(FILE *output, const semantic_body::Inventory &inventory);
