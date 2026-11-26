#include "nioro/core/FileSystem.h"

#include <fstream>
#include <sstream>

namespace nioro::fs {

namespace {
std::optional<std::string> diskReader(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return std::nullopt;
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

Reader& currentReader() {
    static Reader reader = diskReader;
    return reader;
}
}  // namespace

void setReader(Reader reader) { currentReader() = reader ? std::move(reader) : Reader(diskReader); }

std::optional<std::string> readFile(const std::string& path) { return currentReader()(path); }

std::string join(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    if (a.back() == '/') return a + b;
    return a + "/" + b;
}

}  // namespace nioro::fs
