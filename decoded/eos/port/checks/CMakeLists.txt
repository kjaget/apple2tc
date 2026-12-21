add_executable(eos-data-check
  data_parity.cpp)
target_include_directories(eos-data-check PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../data/generated)

add_executable(eos-vector-check
  state_trace.cpp
  vector_codec.cpp
  eos_probe_adapter.cpp)
target_include_directories(eos-vector-check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(eos-model-check
  eos_model_check.cpp)
target_link_libraries(eos-model-check PRIVATE eos-port-core)

add_executable(eos-rules-check
  eos_rules_check.cpp)
target_link_libraries(eos-rules-check PRIVATE eos-port-core)

add_executable(eos-flow-check
  eos_flow_check.cpp)
target_link_libraries(eos-flow-check PRIVATE eos-port-core)

if(COMMAND add_a2_program)
add_executable(eos-host-check
  eos_host_check.cpp
  ../a2/A2Host.cpp
  ../a2/A2HostAudio.cpp
  ../a2/A2HostInput.cpp
  ../a2/A2Presenter.cpp
  ../engine/EosEngine.cpp)
target_include_directories(eos-host-check PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../include)
target_link_libraries(eos-host-check PRIVATE a2host a2io eos-port-core)
endif()

add_executable(eos-playthrough-check
  playthrough_check.cpp)
target_link_libraries(eos-playthrough-check PRIVATE eos-port-core)

if(COMMAND add_a2_program)
add_executable(eos-visual-state-check
  visual_state_check.cpp
  ../a2/A2Host.cpp
  ../a2/A2HostAudio.cpp
  ../a2/A2HostInput.cpp
  ../a2/A2Presenter.cpp
  ../engine/EosEngine.cpp)
target_include_directories(eos-visual-state-check PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/../../../../include)
target_link_libraries(eos-visual-state-check PRIVATE a2host a2io eos-port-core)
endif()

add_executable(eos-app-flow-check
  app_flow_check.cpp)
target_link_libraries(eos-app-flow-check PRIVATE eos-port-core)

add_executable(eos-playable-rules-check
  playable_rules_check.cpp)
target_link_libraries(eos-playable-rules-check PRIVATE eos-port-core)

add_executable(eos-gameplay-scene-check
  gameplay_scene_check.cpp)
target_link_libraries(eos-gameplay-scene-check PRIVATE eos-port-core)

# checks/q_<name>.cpp -> eos-q_<name>; checks/ui_<name>.cpp -> eos-ui_<name>.
# None links SDL.
file(GLOB EOS_Q_CHECKS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/q_*.cpp)
foreach(src ${EOS_Q_CHECKS})
  get_filename_component(name ${src} NAME_WE)
  add_executable(eos-${name} ${src})
  target_link_libraries(eos-${name} PRIVATE eos-port-core)
endforeach()

file(GLOB EOS_UI_CHECKS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/ui_*.cpp)
foreach(src ${EOS_UI_CHECKS})
  get_filename_component(name ${src} NAME_WE)
  add_executable(eos-${name} ${src})
  target_link_libraries(eos-${name} PRIVATE eos-frontend)
endforeach()
