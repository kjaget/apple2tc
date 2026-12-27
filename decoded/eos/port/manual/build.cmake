# Run by the target owi-manual (manual.cmake). A file is replaced only when its content changed.
set(here ${CMAKE_CURRENT_LIST_DIR})

execute_process(COMMAND ${MODULES} OUTPUT_FILE ${WORK}/modules.json COMMAND_ERROR_IS_FATAL ANY)
configure_file(${WORK}/modules.json ${here}/modules.json COPYONLY) # only if different

execute_process(
  COMMAND ${TYPST} compile --root ${here} --ignore-system-fonts
    --font-path ${FONTS} --font-path ${here}/fonts ${here}/manual.typ ${WORK}/manual.pdf
  COMMAND_ERROR_IS_FATAL ANY)
file(SHA256 ${WORK}/manual.pdf new)
set(old "")
if(EXISTS ${here}/manual.pdf)
  file(SHA256 ${here}/manual.pdf old)
endif()
if(new STREQUAL old)
  message(STATUS "manual/manual.pdf is up to date")
else()
  configure_file(${WORK}/manual.pdf ${here}/manual.pdf COPYONLY)
  message(STATUS "manual/manual.pdf written anew")
endif()
