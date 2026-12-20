cmake_minimum_required(VERSION 3.16)
project(eos_vector_checks LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(eos-data-check
  data_parity.cpp)
target_include_directories(eos-data-check PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../data/generated)

add_executable(eos-vector-check
  state_trace.cpp
  vector_codec.cpp
  eos_probe_adapter.cpp)
target_include_directories(eos-vector-check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(eos-model-check
  eos_model_check.cpp
  ../game/Game.cpp
  ../game/Controller.cpp
  ../game/Setup.cpp
  ../game/Turn.cpp
  ../game/finance/Finance.cpp
  ../game/construction/Construction.cpp
  ../model/Megacredits.cpp
  ../model/Rng.cpp
  ../state/State.cpp
  ../state/serialization.cpp)

add_executable(eos-rules-check
  eos_rules_check.cpp
  ../game/finance/Finance.cpp
  ../game/construction/Construction.cpp)

add_executable(eos-flow-check
  eos_flow_check.cpp
  ../game/Game.cpp
  ../game/Controller.cpp
  ../game/Setup.cpp
  ../game/Turn.cpp
  ../game/finance/Finance.cpp
  ../game/construction/Construction.cpp
  ../state/State.cpp
  ../state/serialization.cpp
  ../model/Rng.cpp)

add_executable(eos-scene-check
  eos_scene_check.cpp
  ../a2/A2Host.cpp
  ../a2/A2HostAudio.cpp
  ../a2/A2HostInput.cpp
  ../a2/A2HostSave.cpp
  ../a2/A2HostRenderer.cpp
  ../ui/Application.cpp
  ../engine/EosEngine.cpp
  ../game/Game.cpp
  ../game/Controller.cpp
  ../game/Setup.cpp
  ../game/Turn.cpp
  ../game/finance/Finance.cpp
  ../game/construction/Construction.cpp
  ../state/State.cpp
  ../state/serialization.cpp
  ../model/Rng.cpp)
target_include_directories(eos-scene-check PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../include)
target_link_libraries(eos-scene-check PRIVATE a2host a2io)

add_executable(eos-playthrough-check
  playthrough_check.cpp
  ../ui/Application.cpp
  ../ui/StartupPresenter.cpp
  ../ui/GamePresenter.cpp
  ../game/Game.cpp
  ../game/Controller.cpp
  ../game/Setup.cpp
  ../game/Turn.cpp
  ../game/finance/Finance.cpp
  ../game/construction/Construction.cpp
  ../state/State.cpp
  ../state/serialization.cpp
  ../model/Rng.cpp)

add_executable(eos-visual-state-check
  visual_state_check.cpp
  ../a2/A2Host.cpp
  ../a2/A2HostAudio.cpp
  ../a2/A2HostInput.cpp
  ../a2/A2HostSave.cpp
  ../a2/A2HostRenderer.cpp
  ../ui/Application.cpp
  ../ui/StartupPresenter.cpp
  ../ui/GamePresenter.cpp
  ../engine/EosEngine.cpp
  ../game/Game.cpp
  ../game/Controller.cpp
  ../game/Setup.cpp
  ../game/Turn.cpp
  ../game/finance/Finance.cpp
  ../game/construction/Construction.cpp
  ../state/State.cpp
  ../state/serialization.cpp
  ../model/Rng.cpp)
target_include_directories(eos-visual-state-check PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../include)
target_link_libraries(eos-visual-state-check PRIVATE a2host a2io)

add_executable(eos-app-flow-check
  app_flow_check.cpp
  ../ui/Application.cpp
  ../ui/StartupPresenter.cpp
  ../ui/GamePresenter.cpp
  ../game/Game.cpp
  ../game/Controller.cpp
  ../game/Setup.cpp
  ../game/Turn.cpp
  ../game/finance/Finance.cpp
  ../game/construction/Construction.cpp
  ../state/State.cpp
  ../state/serialization.cpp
  ../model/Rng.cpp)

add_executable(eos-playable-rules-check
  playable_rules_check.cpp
  ../ui/Application.cpp
  ../ui/StartupPresenter.cpp
  ../ui/GamePresenter.cpp
  ../game/Game.cpp
  ../game/Controller.cpp
  ../game/Setup.cpp
  ../game/Turn.cpp
  ../game/finance/Finance.cpp
  ../game/construction/Construction.cpp
  ../state/State.cpp
  ../state/serialization.cpp
  ../model/Rng.cpp)
