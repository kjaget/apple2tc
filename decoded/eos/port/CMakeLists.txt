cmake_minimum_required(VERSION 3.20)
project(eos_port LANGUAGES C CXX)

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()

# The SDL3 application (T16). Everything else builds without SDL.
option(EOS_BUILD_APP "Build the SDL3 application" ON)

# Dear ImGui core only; backends are used by the application.
add_library(eos-imgui STATIC
  external/imgui/imgui.cpp
  external/imgui/imgui_draw.cpp
  external/imgui/imgui_tables.cpp
  external/imgui/imgui_widgets.cpp
)
target_include_directories(eos-imgui PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui
  ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(eos-imgui PUBLIC
  IMGUI_USER_CONFIG=\"frontend/imgui/eos_imconfig.h\")

# Everything that does not depend on the Apple II host: data, model, state,
# rules, UI, the Session and the file save storage. Hosts and checks link it.
file(GLOB EOS_CORE_GLOB_SOURCES CONFIGURE_DEPENDS
  game/queries/*.cpp
  app/GameSession.cpp)

add_library(eos-port-core STATIC
  app/Session.cpp
  ${EOS_CORE_GLOB_SOURCES}
  ports/Clock.cpp
  ports/FileSaveStorage.cpp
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

target_include_directories(eos-port-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

file(GLOB EOS_FRONTEND_SOURCES CONFIGURE_DEPENDS
  frontend/*.cpp
  frontend/imgui/*.cpp
  frontend/screens/*.cpp)
add_library(eos-frontend STATIC ${EOS_FRONTEND_SOURCES})
target_link_libraries(eos-frontend PUBLIC eos-imgui eos-port-core)

# The Apple II host adapter exists only inside apple2tc (removed by T17).
if(COMMAND add_a2_program)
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
endif()

add_subdirectory(checks)
