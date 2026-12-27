# The module runs only in the file conversion worker.
file(READ "${INPUT}" bytes HEX)
string(REGEX REPLACE "(..)" "0x\\1," bytes "${bytes}")
string(REGEX REPLACE "((0x..,)(0x..,)(0x..,)(0x..,)(0x..,)(0x..,)(0x..,)(0x..,))" "\\1\n" bytes "${bytes}")
file(WRITE "${OUTPUT}" "#include <cstddef>\nnamespace SdkStretchData {\nextern const unsigned char module[] = {\n${bytes}\n};\nextern const std::size_t size = sizeof(module);\n}\n")
