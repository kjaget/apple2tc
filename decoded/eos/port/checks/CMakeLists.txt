add_executable(eos-data-check
  data_parity.cpp)
target_include_directories(eos-data-check PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../data/generated)

add_executable(eos-model-check
  eos_model_check.cpp)
target_link_libraries(eos-model-check PRIVATE eos-port-core)

add_executable(eos-rules-check
  eos_rules_check.cpp)
target_link_libraries(eos-rules-check PRIVATE eos-port-core)

add_executable(eos-flow-check
  eos_flow_check.cpp)
target_link_libraries(eos-flow-check PRIVATE eos-port-core)

add_executable(eos-playable-rules-check
  playable_rules_check.cpp)
target_link_libraries(eos-playable-rules-check PRIVATE eos-port-core)

add_executable(eos-settle-replay
  settle_replay.cpp
  replay/OriginalState.cpp)
target_link_libraries(eos-settle-replay PRIVATE eos-port-core)
target_include_directories(eos-settle-replay PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/..)

# checks/q_<name>.cpp -> eos-q_<name>; checks/ui_<name>.cpp -> eos-ui_<name>.
# None links SDL.
file(GLOB EOS_Q_CHECKS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/q_*.cpp)
foreach(src ${EOS_Q_CHECKS})
  get_filename_component(name ${src} NAME_WE)
  add_executable(eos-${name} ${src})
  target_link_libraries(eos-${name} PRIVATE eos-port-core)
endforeach()

# q_computer_player and q_expert_player play their games on several threads (Parallel.hpp).
find_package(Threads REQUIRED)
target_link_libraries(eos-q_computer_player PRIVATE Threads::Threads)
target_link_libraries(eos-q_expert_player PRIVATE Threads::Threads)
target_link_libraries(eos-q_same_time PRIVATE Threads::Threads)
target_link_libraries(eos-q_stand_in PRIVATE Threads::Threads)

# q_session and q_winner drive the front end state (frontend/UiState.cpp);
# q_money_entry drives frontend/MoneyEntry.cpp.
target_link_libraries(eos-q_session PRIVATE eos-frontend)
target_link_libraries(eos-q_winner PRIVATE eos-frontend)
target_link_libraries(eos-q_money_entry PRIVATE eos-frontend)

# q_shuttle_schedule imports the original's RAM.
target_sources(eos-q_shuttle_schedule PRIVATE replay/OriginalState.cpp)
target_include_directories(eos-q_shuttle_schedule PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)

# Games after some play and the list of all pages, for checks and for eos-shot.
add_library(eos-demo STATIC demo/DemoGame.cpp demo/Pages.cpp)
target_link_libraries(eos-demo PUBLIC eos-frontend)

file(GLOB EOS_UI_CHECKS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/ui_*.cpp)
foreach(src ${EOS_UI_CHECKS})
  get_filename_component(name ${src} NAME_WE)
  add_executable(eos-${name} ${src})
  target_link_libraries(eos-${name} PRIVATE eos-frontend eos-demo)
endforeach()
# ui_seat_view draws what net/SeatView gives a client.
target_link_libraries(eos-ui_seat_view PRIVATE eos-net)
# ui_settings reads and writes the settings as the program does (frontend/host/Settings.cpp, no SDL).
target_sources(eos-ui_settings PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../frontend/host/Settings.cpp)

# checks/n_<name>.cpp -> eos-n_<name>: the network checks (group net of run-checks.sh).
file(GLOB EOS_N_CHECKS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/n_*.cpp)
foreach(src ${EOS_N_CHECKS})
  get_filename_component(name ${src} NAME_WE)
  add_executable(eos-${name} ${src})
  target_link_libraries(eos-${name} PRIVATE eos-net eos-net-socket)
endforeach()
# n_compatible replays what the first build of the protocol number recorded.
target_compile_definitions(eos-n_compatible PRIVATE
  EOS_VECTORS="${CMAKE_CURRENT_SOURCE_DIR}/vectors")
# n_play drives the program's network layer (frontend/host/NetPlay.cpp, no SDL).
target_sources(eos-n_play PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../frontend/host/NetPlay.cpp)
target_link_libraries(eos-n_play PRIVATE eos-frontend)

# eos-net-bot: the other players, for a person who tests alone. Not a check.
add_executable(eos-net-bot net_bot.cpp)
target_link_libraries(eos-net-bot PRIVATE eos-net eos-net-socket)
