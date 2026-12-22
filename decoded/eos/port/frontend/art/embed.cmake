# cmake -DIN=module_art.png -DOUT=module_art.cpp -P embed.cmake: the file as a C++ array.
file(READ "${IN}" hex HEX)
string(REGEX REPLACE "(................................)" "\\1\n" hex "${hex}")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," hex "${hex}")
file(WRITE "${OUT}" "#include <cstddef>\n"
  "extern const unsigned char kModuleArtPng[];\nextern const std::size_t kModuleArtPngSize;\n"
  "const unsigned char kModuleArtPng[] = {\n${hex}};\n"
  "const std::size_t kModuleArtPngSize = sizeof(kModuleArtPng);\n")
