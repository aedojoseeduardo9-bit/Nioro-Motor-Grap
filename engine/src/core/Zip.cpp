#include "nioro/core/Zip.h"

#include <filesystem>
#include <fstream>

namespace nioro {

uint32_t crc32(const uint8_t* data, size_t size, uint32_t crc) {
    static uint32_t table[256];
    static bool ready = false;
    if (!ready) {
        for (uint32_t n = 0; n < 256; ++n) {
            uint32_t c = n;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[n] = c;
        }
        ready = true;
    }
    crc = ~crc;
    for (size_t i = 0; i < size; ++i) crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    return ~crc;
}

namespace {
void put16(std::vector<uint8_t>& v, uint32_t x) { v.push_back(uint8_t(x)); v.push_back(uint8_t(x >> 8)); }
void put32(std::vector<uint8_t>& v, uint32_t x) { put16(v, x & 0xFFFF); put16(v, x >> 16); }
}  // namespace

void ZipWriter::add(const std::string& name, const std::vector<uint8_t>& data, uint32_t mode) {
    Entry e{name, crc32(data.data(), data.size()), static_cast<uint32_t>(data.size()),
            static_cast<uint32_t>(out_.size()), mode, false};
    put32(out_, 0x04034b50);
    put16(out_, 20); put16(out_, 0x0800);  // version, bandera UTF-8
    put16(out_, 0);                        // sin comprimir
    put16(out_, 0); put16(out_, 0x21);     // hora / fecha (1980-01-01)
    put32(out_, e.crc); put32(out_, e.size); put32(out_, e.size);
    put16(out_, static_cast<uint32_t>(name.size())); put16(out_, 0);
    out_.insert(out_.end(), name.begin(), name.end());
    out_.insert(out_.end(), data.begin(), data.end());
    entries_.push_back(e);
}

void ZipWriter::addDirectory(const std::string& name) {
    std::string n = name.empty() || name.back() == '/' ? name : name + "/";
    add(n, {}, 0755);
    entries_.back().dir = true;
}

bool ZipWriter::addFolder(const std::string& diskPath, const std::string& prefix) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path root = fs::path(reinterpret_cast<const char8_t*>(diskPath.c_str()));
    if (!fs::is_directory(root, ec)) return false;
    addDirectory(prefix);
    for (auto it = fs::recursive_directory_iterator(root, ec); it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (ec) return false;
        auto rel8 = fs::relative(it->path(), root, ec).generic_u8string();
        std::string rel = prefix + "/" + std::string(rel8.begin(), rel8.end());
        if (it->is_directory(ec)) {
            addDirectory(rel);
            continue;
        }
        std::ifstream in(it->path(), std::ios::binary);
        std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        auto perms = fs::status(it->path(), ec).permissions();
        bool exec = (perms & fs::perms::owner_exec) != fs::perms::none;
        add(rel, data, exec ? 0755 : 0644);
    }
    return true;
}

const std::vector<uint8_t>& ZipWriter::bytes() {
    final_ = out_;
    uint32_t cdStart = static_cast<uint32_t>(final_.size());
    for (const Entry& e : entries_) {
        put32(final_, 0x02014b50);
        put16(final_, (3 << 8) | 20);  // creado en Unix (para guardar permisos)
        put16(final_, 20); put16(final_, 0x0800); put16(final_, 0);
        put16(final_, 0); put16(final_, 0x21);
        put32(final_, e.crc); put32(final_, e.size); put32(final_, e.size);
        put16(final_, static_cast<uint32_t>(e.name.size())); put16(final_, 0); put16(final_, 0);
        put16(final_, 0); put16(final_, 0);
        uint32_t attr = ((e.dir ? 0040000u : 0100000u) | e.mode) << 16;
        if (e.dir) attr |= 0x10;
        put32(final_, attr);
        put32(final_, e.offset);
        final_.insert(final_.end(), e.name.begin(), e.name.end());
    }
    uint32_t cdSize = static_cast<uint32_t>(final_.size()) - cdStart;
    put32(final_, 0x06054b50);
    put16(final_, 0); put16(final_, 0);
    put16(final_, static_cast<uint32_t>(entries_.size())); put16(final_, static_cast<uint32_t>(entries_.size()));
    put32(final_, cdSize); put32(final_, cdStart); put16(final_, 0);
    return final_;
}

bool ZipWriter::save(const std::string& path) const {
    ZipWriter copy = *this;
    const auto& b = copy.bytes();
    std::ofstream out(std::filesystem::path(reinterpret_cast<const char8_t*>(path.c_str())), std::ios::binary);
    out.write(reinterpret_cast<const char*>(b.data()), static_cast<std::streamsize>(b.size()));
    return static_cast<bool>(out);
}

}  // namespace nioro
