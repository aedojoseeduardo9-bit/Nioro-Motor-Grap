// Nioro Motor Grap - Creador de archivos ZIP propio (sin librerias externas).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace nioro {

uint32_t crc32(const uint8_t* data, size_t size, uint32_t crc = 0);

class ZipWriter {
public:
    // mode: permisos Unix (0644 archivos, 0755 ejecutables).
    void add(const std::string& name, const std::vector<uint8_t>& data, uint32_t mode = 0644);
    void addDirectory(const std::string& name);
    // Agrega una carpeta del disco completa bajo el prefijo dado.
    bool addFolder(const std::string& diskPath, const std::string& prefix);
    bool save(const std::string& path) const;
    const std::vector<uint8_t>& bytes();

private:
    struct Entry {
        std::string name;
        uint32_t crc, size, offset, mode;
        bool dir;
    };
    std::vector<uint8_t> out_;
    std::vector<Entry> entries_;
    std::vector<uint8_t> final_;
};

}  // namespace nioro
