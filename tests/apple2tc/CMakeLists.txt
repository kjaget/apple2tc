# Copyright (c) Tzvetan Mikov.
#
# This source code is licensed under the MIT license found in the
# LICENSE file in the root directory of this source tree.

add_executable(generation-state-canonicalization-test
  generation-state-canonicalization-test.cpp
)
target_include_directories(generation-state-canonicalization-test PRIVATE
  ${APPLE2TC_ROOT_DIR}/tools/apple2tc
)

add_executable(disassembly-reuse-test disassembly-reuse-test.cpp)
target_include_directories(disassembly-reuse-test PRIVATE ${APPLE2TC_ROOT_DIR}/tools/apple2tc)

add_executable(variant-plan-test variant-plan-test.cpp)
target_include_directories(variant-plan-test PRIVATE ${APPLE2TC_ROOT_DIR}/tools/apple2tc)
target_link_libraries(variant-plan-test d6502)

add_executable(site-table-benchmark site-table-benchmark.cpp)
target_include_directories(site-table-benchmark PRIVATE ${APPLE2TC_ROOT_DIR}/tools/apple2tc)
target_link_libraries(site-table-benchmark d6502)

add_executable(replacement-regions-test
  replacement-regions-test.cpp
  ${APPLE2TC_ROOT_DIR}/tools/apple2tc/ReplacementRegions.cpp
)
target_include_directories(replacement-regions-test PRIVATE ${APPLE2TC_ROOT_DIR}/tools/apple2tc)
