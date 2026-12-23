# The balance simulator (README.md). It links the game's own rules and no SDL.
find_package(Threads REQUIRED)
add_executable(eos-balance-sim
  Layout.cpp
  Main.cpp
  Missions.cpp
  Sim.cpp
  Strategist.cpp)
target_link_libraries(eos-balance-sim PRIVATE eos-port-core Threads::Threads)
