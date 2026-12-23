# cmake -DIN=module_art.png -DOUT=module_art.cpp -DNAME=kModuleArtPng -P embed.cmake: the file
# as a C++ array NAME and its size NAMESize.
file(READ "${IN}" hex HEX)
string(REGEX REPLACE "(................................)" "\\1\n" hex "${hex}")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," hex "${hex}")
file(WRITE "${OUT}" "#include <cstddef>\n"
  "extern const unsigned char ${NAME}[];\nextern const std::size_t ${NAME}Size;\n"
  "const unsigned char ${NAME}[] = {\n${hex}};\n"
  "const std::size_t ${NAME}Size = sizeof(${NAME});\n")
