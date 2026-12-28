add_executable(owi-data-check
  data_parity.cpp)
target_include_directories(owi-data-check PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../data/generated)

add_executable(owi-model-check
  eos_model_check.cpp)
target_link_libraries(owi-model-check PRIVATE owi-port-core)

add_executable(owi-rules-check
  eos_rules_check.cpp)
target_link_libraries(owi-rules-check PRIVATE owi-port-core)

add_executable(owi-flow-check
  eos_flow_check.cpp)
target_link_libraries(owi-flow-check PRIVATE owi-port-core)

add_executable(owi-playable-rules-check
  playable_rules_check.cpp)
target_link_libraries(owi-playable-rules-check PRIVATE owi-port-core)

add_executable(owi-settle-replay
  settle_replay.cpp
  replay/OriginalState.cpp)
target_link_libraries(owi-settle-replay PRIVATE owi-port-core)
target_include_directories(owi-settle-replay PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/..)

# checks/q_<name>.cpp -> owi-q_<name>; checks/ui_<name>.cpp -> owi-ui_<name>.
# None links SDL.
file(GLOB EOS_Q_CHECKS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/q_*.cpp)
foreach(src ${EOS_Q_CHECKS})
  get_filename_component(name ${src} NAME_WE)
  add_executable(owi-${name} ${src})
  target_link_libraries(owi-${name} PRIVATE owi-port-core)
endforeach()

# q_computer_player, q_expert_player and others play their games on several threads (Parallel.hpp).
find_package(Threads REQUIRED)
target_link_libraries(owi-q_computer_player PRIVATE Threads::Threads)
target_link_libraries(owi-q_expert_player PRIVATE Threads::Threads)
target_link_libraries(owi-q_play_on PRIVATE Threads::Threads)
target_link_libraries(owi-q_same_time PRIVATE Threads::Threads)
target_link_libraries(owi-q_stand_in PRIVATE Threads::Threads)

# q_session and q_winner drive the front end state (frontend/UiState.cpp);
# q_money_entry drives frontend/MoneyEntry.cpp.
target_link_libraries(owi-q_session PRIVATE owi-frontend)
target_link_libraries(owi-q_winner PRIVATE owi-frontend)
target_link_libraries(owi-q_money_entry PRIVATE owi-frontend)

# q_shuttle_schedule imports the original's RAM.
target_sources(owi-q_shuttle_schedule PRIVATE replay/OriginalState.cpp)
target_include_directories(owi-q_shuttle_schedule PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)

# Games after some play and the list of all pages, for checks and for owi-shot.
add_library(owi-demo STATIC demo/DemoGame.cpp demo/Pages.cpp)
target_link_libraries(owi-demo PUBLIC owi-frontend)

file(GLOB EOS_UI_CHECKS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/ui_*.cpp)
foreach(src ${EOS_UI_CHECKS})
  get_filename_component(name ${src} NAME_WE)
  add_executable(owi-${name} ${src})
  target_link_libraries(owi-${name} PRIVATE owi-frontend owi-demo)
endforeach()
# ui_seat_view draws what net/SeatView gives a client.
target_link_libraries(owi-ui_seat_view PRIVATE owi-net)
# ui_settings reads and writes the settings as the program does (frontend/host/Settings.cpp, no SDL).
target_sources(owi-ui_settings PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../frontend/host/Settings.cpp)
# ui_templates does the same with the file of the station templates (TemplateFile.cpp, no SDL), and
# q_blueprint builds the stations of the demo games again.
target_sources(owi-ui_templates PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../frontend/host/TemplateFile.cpp)
target_link_libraries(owi-q_blueprint PRIVATE owi-demo)

# checks/n_<name>.cpp -> owi-n_<name>: the network checks (group net of run-checks.sh).
file(GLOB EOS_N_CHECKS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/n_*.cpp)
foreach(src ${EOS_N_CHECKS})
  get_filename_component(name ${src} NAME_WE)
  add_executable(owi-${name} ${src})
  target_link_libraries(owi-${name} PRIVATE owi-net owi-net-socket)
  if(name MATCHES "^n_relay")
    target_link_libraries(owi-${name} PRIVATE owi-relay-core)
  endif()
endforeach()
# n_compatible replays what the first build of the protocol number recorded.
target_compile_definitions(owi-n_compatible PRIVATE
  EOS_VECTORS="${CMAKE_CURRENT_SOURCE_DIR}/vectors")
# n_play drives the program's network layer (frontend/host/NetPlay.cpp, no SDL).
target_sources(owi-n_play PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../frontend/host/NetPlay.cpp)
target_link_libraries(owi-n_play PRIVATE owi-frontend owi-relay-core)

# owi-net-bot: the other players, for a person who tests alone. Not a check.
add_executable(owi-net-bot net_bot.cpp)
target_link_libraries(owi-net-bot PRIVATE owi-net owi-net-socket)

# owi-net-load: the relay under load, against a running owi-relay. Not a check of a group.
add_executable(owi-net-load net_load.cpp)
target_link_libraries(owi-net-load PRIVATE owi-net owi-net-socket)
