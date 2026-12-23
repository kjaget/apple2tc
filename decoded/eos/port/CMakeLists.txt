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

# Everything that does not depend on the SDL host: model, state, rules and the
# game session. Hosts and checks link it.
file(GLOB EOS_CORE_GLOB_SOURCES CONFIGURE_DEPENDS
  game/queries/*.cpp
  game/settlement/*.cpp
  app/GameSession.cpp)

add_library(eos-port-core STATIC
  ${EOS_CORE_GLOB_SOURCES}
  model/Megacredits.cpp
  model/Rng.cpp
  state/Rebalanced.cpp
  state/State.cpp
  state/serialization.cpp
  game/Controller.cpp
  game/Game.cpp
  game/Setup.cpp
  game/Quarter.cpp
  game/commands/Activities.cpp
  game/commands/Money.cpp
  game/commands/Placement.cpp
  game/commands/Stations.cpp
  game/finance/Finance.cpp
  game/finance/LastQuarter.cpp
  game/finance/ThisQuarter.cpp
  game/construction/Construction.cpp
  game/activities/Activities.cpp
  game/activities/ShuttleSchedule.cpp
  game/events/Events.cpp
  game/opponents/Opponents.cpp
  game/opponents/expert/Board.cpp
  game/opponents/expert/Layout.cpp
  game/opponents/expert/MissionGoals.cpp
  game/opponents/expert/Rules.cpp
  game/opponents/expert/Strategist.cpp
  game/opponents/expert/StreamRandom.cpp
  game/scoring/Scoring.cpp
)

target_include_directories(eos-port-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

file(GLOB EOS_FRONTEND_SOURCES CONFIGURE_DEPENDS
  frontend/*.cpp
  frontend/art/*.cpp
  frontend/imgui/*.cpp
  frontend/screens/*.cpp)
add_library(eos-frontend STATIC ${EOS_FRONTEND_SOURCES})
target_link_libraries(eos-frontend PUBLIC eos-imgui eos-port-core)

# The native SDL3 + Dear ImGui application (T16). SDL3 release-3.4.22 comes from
# the system when version 3.4 or newer is installed, else from a pinned tarball
# built static.
if(EOS_BUILD_APP)
  find_package(SDL3 3.4 CONFIG QUIET)
  if(SDL3_FOUND)
    set(EOS_SDL3_TARGET SDL3::SDL3)
  else()
    include(FetchContent)
    set(SDL_STATIC ON CACHE BOOL "" FORCE)
    set(SDL_SHARED OFF CACHE BOOL "" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
    set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL3
      URL https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz
      URL_HASH SHA256=60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427)
    FetchContent_MakeAvailable(SDL3)
    set(EOS_SDL3_TARGET SDL3::SDL3)
  endif()

  find_package(OpenGL REQUIRED)

  # Dear ImGui platform and renderer backends (OpenGL 3.3 core).
  add_library(eos-imgui-backends STATIC
    external/imgui/backends/imgui_impl_sdl3.cpp
    external/imgui/backends/imgui_impl_opengl3.cpp)
  target_include_directories(eos-imgui-backends PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui/backends)
  target_link_libraries(eos-imgui-backends PUBLIC eos-imgui ${EOS_SDL3_TARGET}
    ${CMAKE_DL_LIBS})

  # The module and station pictures, embedded in the program.
  set(EOS_ART_DIR ${CMAKE_CURRENT_SOURCE_DIR}/frontend/art)
  set(EOS_ART_CPP)
  foreach(art module_art:kModuleArtPng station_art_25:kStationArt25Png
      station_art_50:kStationArt50Png station_art_75:kStationArt75Png
      station_art_100:kStationArt100Png)
    string(REPLACE ":" ";" art ${art})
    list(GET art 0 file)
    list(GET art 1 name)
    set(cpp ${CMAKE_CURRENT_BINARY_DIR}/${file}.cpp)
    add_custom_command(OUTPUT ${cpp}
      COMMAND ${CMAKE_COMMAND} -DIN=${EOS_ART_DIR}/${file}.png -DOUT=${cpp} -DNAME=${name}
        -P ${EOS_ART_DIR}/embed.cmake
      DEPENDS ${EOS_ART_DIR}/${file}.png ${EOS_ART_DIR}/embed.cmake
      VERBATIM)
    list(APPEND EOS_ART_CPP ${cpp})
  endforeach()

  add_executable(eos-modern
    ${EOS_ART_CPP}
    frontend/host/ArtTexture.cpp
    frontend/host/Main.cpp
    frontend/host/FileDialogs.cpp
    frontend/host/GlDevice.cpp)
  target_link_libraries(eos-modern PRIVATE eos-frontend eos-imgui-backends eos-port-core
    ${EOS_SDL3_TARGET} OpenGL::GL)
endif()

add_subdirectory(checks)
add_subdirectory(balance)
