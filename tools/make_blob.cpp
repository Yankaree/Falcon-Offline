// Build-time helper: turns a file into a C++ source file that carries its bytes, so the client can hold a
// picture of its own (the Falcon mark on the video settings pages) without shipping a loose file next to it.
//
//   make_blob <in file> <out.cpp> <header to include> <array name> <size name>
//
// The generated file defines the two names in whatever namespace they are written with (`falcon::kFoo`).

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 6) {
        std::fprintf(stderr, "usage: make_blob <in> <out.cpp> <header> <array> <size>\n");
        return 2;
    }
    const std::string inPath = argv[1];
    const std::string outPath = argv[2];
    const std::string header = argv[3];
    const std::string array = argv[4];
    const std::string sizeName = argv[5];

    std::ifstream in(inPath, std::ios::binary);
    if (!in) {
        std::fprintf(stderr, "make_blob: cannot read %s\n", inPath.c_str());
        return 1;
    }
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (bytes.empty()) {
        std::fprintf(stderr, "make_blob: %s is empty\n", inPath.c_str());
        return 1;
    }

    std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
    if (!out) {
        std::fprintf(stderr, "make_blob: cannot write %s\n", outPath.c_str());
        return 1;
    }
    out << "// Generated from the file named below by tools/make_blob.cpp. Do not edit.\n";
    out << "#include \"" << header << "\"\n\n";
    out << "const unsigned char " << array << "[] = {\n";
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        if (i % 16 == 0) out << "    ";
        char item[8];
        std::snprintf(item, sizeof(item), "0x%02x,", bytes[i]);
        out << item;
        out << (i % 16 == 15 ? "\n" : " ");
    }
    if (bytes.size() % 16 != 0) out << "\n";
    out << "};\n";
    out << "const std::size_t " << sizeName << " = sizeof(" << array << ");\n";
    return out ? 0 : 1;
}
