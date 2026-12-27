# The game manual:
#
#   ninja -C <build> owi-manual      writes manual/modules.json and manual/manual.pdf
#
# The release archives (packaging/release.cmake) are built after it. It runs every time, since
# the file times of a fresh checkout say nothing. Both files are written from the game's data and
# from the sources alone, and stay as they are when nothing changed.

add_executable(owi-manual-modules EXCLUDE_FROM_ALL ${CMAKE_CURRENT_LIST_DIR}/Modules.cpp)
target_link_libraries(owi-manual-modules PRIVATE owi-port-core)

# Typst, which sets the manual: a system one could be of another version and break the pages
# elsewhere. Fetched when the manual is first built.
include(ExternalProject)
ExternalProject_Add(typst EXCLUDE_FROM_ALL TRUE
  URL https://github.com/typst/typst/releases/download/v0.15.1/typst-x86_64-unknown-linux-musl.tar.xz
  URL_HASH SHA256=a6d077d0a95eed5a2eba715b2dae06be954f624ccbf85758a03f389ded33118c
  CONFIGURE_COMMAND "" BUILD_COMMAND "" INSTALL_COMMAND "")
ExternalProject_Get_Property(typst SOURCE_DIR)

add_custom_target(owi-manual
  COMMAND ${CMAKE_COMMAND}
    -DMODULES=$<TARGET_FILE:owi-manual-modules>
    -DTYPST=${SOURCE_DIR}/typst
    -DFONTS=${EOS_FONT_DIR}
    -DWORK=${CMAKE_CURRENT_BINARY_DIR}
    -P ${CMAKE_CURRENT_LIST_DIR}/build.cmake
  VERBATIM)
add_dependencies(owi-manual owi-manual-modules typst)
unset(SOURCE_DIR)
