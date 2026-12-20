cmake_minimum_required(VERSION 3.16)

# Everything that does not depend on the Apple II host: data, model, state,
# rules, UI, the Session and the file save storage. Hosts and checks link it.
add_library(eos-port-core STATIC
  app/Session.cpp
  ports/Clock.cpp
  ports/FileSaveStorage.cpp
  ports/Input.cpp
  ports/SaveStorage.cpp
  ui/Application.cpp
  ui/GameplayMenus.cpp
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
  game/activities/Activities.cpp
  game/events/Events.cpp
  game/opponents/Opponents.cpp
  game/scoring/Scoring.cpp
  game/settlement/Settlement.cpp
)

add_a2_program(eos-modern
  engine/EosEngine.cpp
  a2/A2Host.cpp
  a2/A2HostAudio.cpp
  a2/A2HostInput.cpp
  a2/A2Presenter.cpp
)

# The adapter and host applications share a2host/a2io.  Do not link the
# 6502 engine: eos-modern is an ordinary C++17 implementation.
target_link_libraries(eos-modern-obj PRIVATE a2host a2io eos-port-core)
target_link_libraries(eos-modern PRIVATE a2host a2io eos-port-core)
target_link_libraries(eos-modern-run PRIVATE a2host a2io eos-port-core)

target_include_directories(eos-modern-obj PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../include)

add_subdirectory(checks)
