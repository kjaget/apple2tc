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
target_link_libraries(generation-state-canonicalization-test d6502)

add_executable(semantic-body-test semantic-body-test.cpp)
target_include_directories(semantic-body-test PRIVATE ${APPLE2TC_ROOT_DIR}/tools/apple2tc)
