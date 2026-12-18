cmake_minimum_required(VERSION 3.16)
project(eos_vector_checks LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(eos-vector-check
  state_trace.cpp
  vector_codec.cpp
  eos_probe_adapter.cpp)
target_include_directories(eos-vector-check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(eos-model-check
  eos_model_check.cpp
  ../model/Megacredits.cpp
  ../model/Rng.cpp
  ../state/State.cpp
  ../state/serialization.cpp)

add_executable(eos-rules-check
  eos_rules_check.cpp
  ../game/finance/Finance.cpp
  ../game/construction/Construction.cpp)
