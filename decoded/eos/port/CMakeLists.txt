cmake_minimum_required(VERSION 3.16)

add_a2_program(eos-modern
  engine/EosEngine.cpp
  a2/A2Host.cpp
  a2/A2HostAudio.cpp
  a2/A2HostInput.cpp
  a2/A2HostSave.cpp
  a2/A2HostRenderer.cpp
  ui/Application.cpp
  ui/StartupPresenter.cpp
  ui/GamePresenter.cpp
  model/Megacredits.cpp
  model/Rng.cpp
  state/State.cpp
  state/serialization.cpp
  game/Controller.cpp
  game/Game.cpp
  game/Setup.cpp
  game/Turn.cpp
  game/finance/Finance.cpp
  game/construction/Construction.cpp
)

# The adapter and host applications share a2host/a2io.  Do not link the
# 6502 engine: eos-modern is an ordinary C++17 implementation.
target_link_libraries(eos-modern-obj PRIVATE a2host a2io)
target_link_libraries(eos-modern PRIVATE a2host a2io)
target_link_libraries(eos-modern-run PRIVATE a2host a2io)

target_include_directories(eos-modern-obj PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../include)

add_subdirectory(checks)
