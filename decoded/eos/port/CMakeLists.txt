cmake_minimum_required(VERSION 3.20)
project(eos_port LANGUAGES C CXX)

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
endif()

# The C++ runtime is linked into the Windows programs, SDL3 included, so that they
# run without the Visual C++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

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
add_library(owi-imgui STATIC
  external/imgui/imgui.cpp
  external/imgui/imgui_draw.cpp
  external/imgui/imgui_tables.cpp
  external/imgui/imgui_widgets.cpp
)
target_include_directories(owi-imgui PUBLIC
  ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui
  ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(owi-imgui PUBLIC
  IMGUI_USER_CONFIG=\"frontend/imgui/eos_imconfig.h\")

# Everything that does not depend on the SDL host: model, state, rules and the
# game session. Hosts and checks link it.
file(GLOB EOS_CORE_GLOB_SOURCES CONFIGURE_DEPENDS
  game/queries/*.cpp
  game/settlement/*.cpp
  app/GameSession.cpp)

add_library(owi-port-core STATIC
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

target_include_directories(owi-port-core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# Appends to the list `out` a source file with `file` as the C++ array `name`.
set(EOS_EMBED ${CMAKE_CURRENT_SOURCE_DIR}/frontend/art/embed.cmake)
function(eos_embed name file out)
  set(cpp ${CMAKE_CURRENT_BINARY_DIR}/embedded/${name}.cpp)
  add_custom_command(OUTPUT ${cpp}
    COMMAND ${CMAKE_COMMAND} -DIN=${file} -DOUT=${cpp} -DNAME=${name} -P ${EOS_EMBED}
    DEPENDS ${file} ${EOS_EMBED}
    VERBATIM)
  set(${out} ${${out}} ${cpp} PARENT_SCOPE)
endfunction()

file(GLOB EOS_FRONTEND_SOURCES CONFIGURE_DEPENDS
  frontend/*.cpp
  frontend/art/*.cpp
  frontend/imgui/*.cpp
  frontend/screens/*.cpp
  frontend/skin/*.cpp)
# The fonts are here and not in the program: the checks measure the texts with them.
set(EOS_FONT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/frontend/skin/data/fonts)
eos_embed(kChakraPetchMedium ${EOS_FONT_DIR}/ChakraPetch-Medium.ttf EOS_FRONTEND_SOURCES)
eos_embed(kChakraPetchSemiBold ${EOS_FONT_DIR}/ChakraPetch-SemiBold.ttf EOS_FRONTEND_SOURCES)
eos_embed(kSegmentDisplay ${EOS_FONT_DIR}/DSEG14Classic-Bold.ttf EOS_FRONTEND_SOURCES)
add_library(owi-frontend STATIC ${EOS_FRONTEND_SOURCES})
target_link_libraries(owi-frontend PUBLIC owi-imgui owi-port-core)

# The network (P17 3.1, 3.2, 3.5): the wire, then the messages and moves, which build with the
# core. net/socket/ (the sockets) has its own target.
file(GLOB EOS_NET_WIRE_SOURCES CONFIGURE_DEPENDS net/wire/*.cpp)
add_library(owi-net-wire STATIC ${EOS_NET_WIRE_SOURCES})
target_include_directories(owi-net-wire PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

# TCP links and the LAN list: they need the wire only. Only net/socket/ includes system headers.
file(GLOB EOS_NET_SOCKET_SOURCES CONFIGURE_DEPENDS net/socket/*.cpp)
add_library(owi-net-socket STATIC ${EOS_NET_SOCKET_SOURCES})
find_package(Threads REQUIRED)
target_link_libraries(owi-net-socket PUBLIC owi-net-wire Threads::Threads)
if(WIN32)
  target_link_libraries(owi-net-socket PUBLIC ws2_32 iphlpapi)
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
add_library(owi-net STATIC ${EOS_NET_SOURCES} ${EOS_FINGERPRINT_CPP})
target_link_libraries(owi-net PUBLIC owi-port-core owi-net-wire)

# The relay server's games and limits. It needs the wire only.
add_library(owi-relay-core STATIC relay/RelayCore.cpp)
target_link_libraries(owi-relay-core PUBLIC owi-net-wire)

# The relay program (P18): it needs the core and the sockets, never SDL, OpenGL or the game.
add_executable(owi-relay relay/Main.cpp)
target_link_libraries(owi-relay PRIVATE owi-relay-core owi-net-socket)

if(EOS_BUILD_APP)
  find_package(OpenGL REQUIRED)

  # Dear ImGui platform and renderer backends (OpenGL 3.3 core).
  add_library(owi-imgui-backends STATIC
    external/imgui/backends/imgui_impl_sdl3.cpp
    external/imgui/backends/imgui_impl_opengl3.cpp)
  target_include_directories(owi-imgui-backends PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/external/imgui/backends)
  target_link_libraries(owi-imgui-backends PUBLIC owi-imgui ${EOS_SDL3_TARGET}
    ${CMAKE_DL_LIBS})

  # The pictures of frontend/art and frontend/skin/data, embedded in the program: as RCDATA
  # resources with MSVC (the compiler is slow on arrays this large), else as C++ arrays with a
  # table of them. frontend/host/ArtTexture.cpp finds each by its path below frontend/.
  set(EOS_FRONTEND_DIR ${CMAKE_CURRENT_SOURCE_DIR}/frontend)
  file(GLOB_RECURSE EOS_PICTURES CONFIGURE_DEPENDS RELATIVE ${EOS_FRONTEND_DIR}
    ${EOS_FRONTEND_DIR}/art/*.png ${EOS_FRONTEND_DIR}/skin/data/*.png)
  if(MSVC)
    set(rc "#pragma code_page(65001)\n")
    foreach(picture ${EOS_PICTURES})
      string(MAKE_C_IDENTIFIER ${picture} name)
      string(APPEND rc "${name} RCDATA \"${EOS_FRONTEND_DIR}/${picture}\"\n")
    endforeach()
    set(EOS_PICTURE_SOURCES ${CMAKE_CURRENT_BINARY_DIR}/pictures.rc)
    file(CONFIGURE OUTPUT ${EOS_PICTURE_SOURCES} CONTENT "${rc}" @ONLY)
    list(TRANSFORM EOS_PICTURES PREPEND ${EOS_FRONTEND_DIR}/ OUTPUT_VARIABLE files)
    set_source_files_properties(${EOS_PICTURE_SOURCES} PROPERTIES OBJECT_DEPENDS "${files}")
  else()
    set(EOS_PICTURE_SOURCES ${CMAKE_CURRENT_BINARY_DIR}/pictures.cpp)
    set(arrays "")
    set(table "")
    foreach(picture ${EOS_PICTURES})
      string(MAKE_C_IDENTIFIER ${picture} name)
      eos_embed(${name} ${EOS_FRONTEND_DIR}/${picture} EOS_PICTURE_SOURCES)
      string(APPEND arrays "extern const unsigned char ${name}[];\n")
      string(APPEND arrays "extern const std::size_t ${name}Size;\n")
      string(APPEND table "    {\"${picture}\", ${name}, ${name}Size},\n")
    endforeach()
    file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/pictures.cpp @ONLY CONTENT
      "#include \"frontend/host/ArtTexture.hpp\"\n${arrays}namespace eos::frontend::host {
extern const Picture kPictures[] = {\n${table}    {nullptr, nullptr, 0}};\n}\n")
  endif()

  add_executable(owi
    ${EOS_PICTURE_SOURCES}
    frontend/host/ArtTexture.cpp
    frontend/host/Main.cpp
    frontend/host/FileDialogs.cpp
    frontend/host/GlDevice.cpp
    frontend/host/NetPlay.cpp
    frontend/host/SavedGames.cpp
    frontend/host/Settings.cpp
    frontend/host/TemplateFile.cpp)
  target_link_libraries(owi PRIVATE owi-frontend owi-imgui-backends owi-port-core
    owi-net owi-net-socket ${EOS_SDL3_TARGET} OpenGL::GL)
  # A window program on Windows (no console); no effect elsewhere.
  set_target_properties(owi PROPERTIES WIN32_EXECUTABLE TRUE)

  # Pictures of the pages without a window, in both looks: owi-shot FOLDER [PAGE...].
  add_executable(owi-shot EXCLUDE_FROM_ALL
    ${EOS_PICTURE_SOURCES}
    frontend/host/ArtTexture.cpp
    frontend/host/GlDevice.cpp
    frontend/host/Shot.cpp)
  target_link_libraries(owi-shot PRIVATE owi-demo owi-frontend owi-imgui-backends owi-port-core
    ${EOS_SDL3_TARGET} OpenGL::GL)
  add_dependencies(owi-shot owi) # which writes the sources of the pictures
endif()

add_subdirectory(checks)
add_subdirectory(balance)

# The release archives, and the targets that build them.
if(EOS_BUILD_APP AND CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  include(packaging/release.cmake)
endif()
