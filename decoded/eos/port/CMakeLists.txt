cmake_minimum_required(VERSION 3.20)
project(eos_port LANGUAGES C CXX)

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()

# The SDL3 application (T16). Everything else builds without SDL.
option(EOS_BUILD_APP "Build the SDL3 application" ON)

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
endif()

# MSVC, for this port's targets only: the block comes after SDL3, so SDL is built
# with its own settings.
if(MSVC)
  add_compile_options(/utf-8 /permissive- /EHsc /bigobj)
  add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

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

# The network (P17 3.1, 3.2, 3.5): the wire, then the messages and moves, which build with the
# core. net/socket/ (the sockets) has its own target.
file(GLOB EOS_NET_WIRE_SOURCES CONFIGURE_DEPENDS net/wire/*.cpp)
add_library(eos-net-wire STATIC ${EOS_NET_WIRE_SOURCES})
target_include_directories(eos-net-wire PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# TCP links and the LAN list: they need the wire only. Only net/socket/ includes system headers.
file(GLOB EOS_NET_SOCKET_SOURCES CONFIGURE_DEPENDS net/socket/*.cpp)
add_library(eos-net-socket STATIC ${EOS_NET_SOCKET_SOURCES})
find_package(Threads REQUIRED)
target_link_libraries(eos-net-socket PUBLIC eos-net-wire Threads::Threads)
if(WIN32)
  target_link_libraries(eos-net-socket PUBLIC ws2_32 iphlpapi)
endif()

# The build fingerprint, written at build time by net/fingerprint.cmake.
set(EOS_FINGERPRINT_INPUTS)
foreach(dir model state game app net)
  file(GLOB_RECURSE EOS_FP_FOUND CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/${dir}/*.cpp ${CMAKE_CURRENT_SOURCE_DIR}/${dir}/*.hpp)
  list(APPEND EOS_FINGERPRINT_INPUTS ${EOS_FP_FOUND})
endforeach()
list(FILTER EOS_FINGERPRINT_INPUTS EXCLUDE REGEX "/net/socket/")
set(EOS_FINGERPRINT_CPP ${CMAKE_CURRENT_BINARY_DIR}/net_fingerprint.cpp)
add_custom_command(OUTPUT ${EOS_FINGERPRINT_CPP}
  COMMAND ${CMAKE_COMMAND} -DPORT=${CMAKE_CURRENT_SOURCE_DIR} -DOUT=${EOS_FINGERPRINT_CPP}
    -P ${CMAKE_CURRENT_SOURCE_DIR}/net/fingerprint.cmake
  DEPENDS ${EOS_FINGERPRINT_INPUTS} ${CMAKE_CURRENT_SOURCE_DIR}/data/generated/manifest.tsv
    ${CMAKE_CURRENT_SOURCE_DIR}/net/fingerprint.cmake
  VERBATIM)

file(GLOB EOS_NET_SOURCES CONFIGURE_DEPENDS net/*.cpp)
add_library(eos-net STATIC ${EOS_NET_SOURCES} ${EOS_FINGERPRINT_CPP})
target_link_libraries(eos-net PUBLIC eos-port-core eos-net-wire)

if(EOS_BUILD_APP)
  find_package(OpenGL REQUIRED)

  # Dear ImGui platform and renderer backends (OpenGL 3.3 core).
  add_library(eos-imgui-backends STATIC
    external/imgui/backends/imgui_impl_sdl3.cpp
    external/imgui/backends/imgui_impl_opengl3.cpp)
  target_include_directories(eos-imgui-backends PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui/backends)
  target_link_libraries(eos-imgui-backends PUBLIC eos-imgui ${EOS_SDL3_TARGET}
    ${CMAKE_DL_LIBS})

  # The module and station pictures, embedded in the program: as RCDATA resources
  # with MSVC (the compiler is slow on arrays this large), else as C++ arrays.
  set(EOS_ART_DIR ${CMAKE_CURRENT_SOURCE_DIR}/frontend/art)
  set(EOS_ART_SOURCES)
  set(EOS_ART_PNGS)
  set(EOS_ART_RC "#pragma code_page(65001)\n")
  foreach(art module_art:kModuleArtPng station_art_25:kStationArt25Png
      station_art_50:kStationArt50Png station_art_75:kStationArt75Png
      station_art_100:kStationArt100Png)
    string(REPLACE ":" ";" art ${art})
    list(GET art 0 file)
    list(GET art 1 name)
    if(MSVC)
      string(APPEND EOS_ART_RC "${name} RCDATA \"${EOS_ART_DIR}/${file}.png\"\n")
      list(APPEND EOS_ART_PNGS ${EOS_ART_DIR}/${file}.png)
    else()
      set(cpp ${CMAKE_CURRENT_BINARY_DIR}/${file}.cpp)
      add_custom_command(OUTPUT ${cpp}
        COMMAND ${CMAKE_COMMAND} -DIN=${EOS_ART_DIR}/${file}.png -DOUT=${cpp} -DNAME=${name}
          -P ${EOS_ART_DIR}/embed.cmake
        DEPENDS ${EOS_ART_DIR}/${file}.png ${EOS_ART_DIR}/embed.cmake
        VERBATIM)
      list(APPEND EOS_ART_SOURCES ${cpp})
    endif()
  endforeach()
  if(MSVC)
    set(rc ${CMAKE_CURRENT_BINARY_DIR}/art.rc)
    file(CONFIGURE OUTPUT ${rc} CONTENT "${EOS_ART_RC}" @ONLY)
    set_source_files_properties(${rc} PROPERTIES OBJECT_DEPENDS "${EOS_ART_PNGS}")
    set(EOS_ART_SOURCES ${rc})
  endif()

  add_executable(eos-modern
    ${EOS_ART_SOURCES}
    frontend/host/ArtTexture.cpp
    frontend/host/Main.cpp
    frontend/host/FileDialogs.cpp
    frontend/host/GlDevice.cpp
    frontend/host/NetPlay.cpp)
  target_link_libraries(eos-modern PRIVATE eos-frontend eos-imgui-backends eos-port-core
    eos-net eos-net-socket ${EOS_SDL3_TARGET} OpenGL::GL)
  # A window program on Windows (no console); no effect elsewhere.
  set_target_properties(eos-modern PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

add_subdirectory(checks)
add_subdirectory(balance)
