# The balance simulator (README.md). It links the game's own rules and no SDL.
find_package(Threads REQUIRED)
add_executable(owi-balance-sim
  Main.cpp
  Sim.cpp)
target_link_libraries(owi-balance-sim PRIVATE owi-port-core Threads::Threads)
