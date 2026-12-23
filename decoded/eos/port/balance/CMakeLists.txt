# The balance simulator (README.md). It links the game's own rules and no SDL.
find_package(Threads REQUIRED)
add_executable(eos-balance-sim
  Main.cpp
  Sim.cpp)
target_link_libraries(eos-balance-sim PRIVATE eos-port-core Threads::Threads)
