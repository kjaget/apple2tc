# Copyright (c) Tzvetan Mikov.
#
# This source code is licensed under the MIT license found in the
# LICENSE file in the root directory of this source tree.

add_executable(generation-tracking-test generation-tracking-test.cpp)
target_include_directories(generation-tracking-test PRIVATE ${APPLE2TC_ROOT_DIR}/external/json/include)
target_link_libraries(generation-tracking-test cpuemu)
