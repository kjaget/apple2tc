# The release archives. Each holds the program, the manual, the tester README and the licenses.
#
#   ninja -C <build> owi-release           Linux tar.gz, built in the container of
#                                          packaging/Dockerfile
#   ninja -C <build> owi-release-windows   Windows zip, built with Visual Studio
#                                          from WSL (windows/build.sh)
#
# Both archives go to build-dist/. The manual is set anew first (manual/manual.cmake), so that
# it cannot be older than its sources or the game's data.

file(STRINGS app/Version.hpp version_line REGEX "kVersion *=")
string(REGEX REPLACE ".*\"(.*)\".*" "\\1" EOS_VERSION "${version_line}")

install(TARGETS owi RUNTIME DESTINATION .)
install(FILES packaging/README-testers.txt DESTINATION . RENAME README.txt)
install(FILES manual/manual.pdf DESTINATION .)
install(FILES external/imgui/LICENSE.txt DESTINATION licenses RENAME DearImGui.txt)
install(FILES ${EOS_FONT_DIR}/ChakraPetch-OFL.txt ${EOS_FONT_DIR}/DSEG-LICENSE.txt
  DESTINATION licenses)
# Set when SDL3 was fetched. A system SDL3 is not linked in, so it is not for release.
if(sdl3_SOURCE_DIR)
  install(FILES ${sdl3_SOURCE_DIR}/LICENSE.txt DESTINATION licenses RENAME SDL3.txt)
endif()

if(WIN32)
  set(CPACK_GENERATOR ZIP)
  set(platform windows-x64)
else()
  set(CPACK_GENERATOR TGZ)
  set(platform linux-${CMAKE_SYSTEM_PROCESSOR})
  set(CPACK_STRIP_FILES ON)
endif()
set(CPACK_PACKAGE_NAME owi)
set(CPACK_PACKAGE_VERSION ${EOS_VERSION})
set(CPACK_PACKAGE_FILE_NAME owi-${EOS_VERSION}-${platform})
include(CPack)

if(CMAKE_HOST_UNIX)
  include(manual/manual.cmake)

  set(dist ${CMAKE_CURRENT_SOURCE_DIR}/build-dist)
  set(image owi-release:22.04)
  execute_process(COMMAND id -u OUTPUT_VARIABLE uid OUTPUT_STRIP_TRAILING_WHITESPACE)
  execute_process(COMMAND id -g OUTPUT_VARIABLE gid OUTPUT_STRIP_TRAILING_WHITESPACE)

  # The source is mounted read-only; the build folder is kept between releases.
  add_custom_target(owi-release
    COMMAND docker build -t ${image} ${CMAKE_CURRENT_SOURCE_DIR}/packaging
    COMMAND ${CMAKE_COMMAND} -E make_directory ${dist}
    COMMAND docker run --rm --memory=8g --user ${uid}:${gid}
      -v ${CMAKE_CURRENT_SOURCE_DIR}:/src:ro -v ${dist}:/dist ${image}
      sh -ec "cmake -G Ninja -S /src -B /dist/linux -DCMAKE_BUILD_TYPE=Release -DOpenGL_GL_PREFERENCE=LEGACY && \
cmake --build /dist/linux -j6 --target owi && \
cpack --config /dist/linux/CPackConfig.cmake -B /dist/linux/package && \
cp /dist/linux/package/*.tar.gz /dist/"
    USES_TERMINAL VERBATIM)

  add_custom_target(owi-release-windows
    COMMAND ${CMAKE_COMMAND} -E env EOS_PACKAGE_DIR=${dist}
      sh ${CMAKE_CURRENT_SOURCE_DIR}/windows/build.sh owi
    USES_TERMINAL VERBATIM)

  add_dependencies(owi-release owi-manual)
  add_dependencies(owi-release-windows owi-manual)
endif()
