// nioro-materials: explora y exporta la biblioteca de materiales.
//   nioro-materials count
//   nioro-materials search madera nogal [--limit 20]
//   nioro-materials find "marmol carrara pulido"
//   nioro-materials export catalogo.json
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>

#include "nioro/material/MaterialLibrary.h"

using nioro::MaterialLibrary;

namespace {

void printMaterial(const MaterialLibrary& lib, uint32_t id) {
    nioro::Material m = lib.get(id);
    std::printf("%6u  %-60s metal=%.2f rugosidad=%.2f\n", id, m.name.c_str(), m.metallic, m.roughness);
}

std::string jsonEscape(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '"' || c == '\\') o += '\\';
        o += c;
    }
    return o;
}

int usage() {
    std::puts("Uso: nioro-materials <count|search|find|export> [argumentos]");
    std::puts("  count                      numero total de materiales");
    std::puts("  search <palabras> [--limit N]");
    std::puts("  find <consulta>            mejor coincidencia");
    std::puts("  export <archivo.json>      exporta el catalogo completo");
    return 1;
}

}  // namespace

int main(int argc, char** argv) {
    MaterialLibrary lib;
    if (argc < 2) return usage();
    std::string cmd = argv[1];

    if (cmd == "count") {
        std::printf("%u\n", lib.count());
        return 0;
    }

    std::string query;
    size_t limit = 50;
    for (int i = 2; i < argc; ++i) {
        if (std::strcmp(argv[i], "--limit") == 0 && i + 1 < argc) {
            limit = std::stoul(argv[++i]);
            continue;
        }
        if (!query.empty()) query += ' ';
        query += argv[i];
    }

    if (cmd == "search") {
        auto ids = lib.search(query, limit);
        for (uint32_t id : ids) printMaterial(lib, id);
        std::printf("%zu resultado(s)\n", ids.size());
        return 0;
    }
    if (cmd == "find") {
        auto id = lib.find(query);
        if (!id) {
            std::puts("No encontrado");
            return 2;
        }
        printMaterial(lib, *id);
        return 0;
    }
    if (cmd == "export") {
        if (query.empty()) return usage();
        std::ofstream out(query);
        if (!out) {
            std::fprintf(stderr, "No se pudo escribir %s\n", query.c_str());
            return 1;
        }
        out << "[\n";
        char buf[512];
        for (uint32_t id = 0; id < lib.count(); ++id) {
            nioro::Material m = lib.get(id);
            std::snprintf(buf, sizeof(buf),
                          "{\"id\":%u,\"name\":\"%s\",\"pattern\":%d,\"metallic\":%.3f,\"roughness\":%.3f,"
                          "\"base\":[%.4f,%.4f,%.4f],\"second\":[%.4f,%.4f,%.4f],\"scale\":%.3f,\"wear\":%.3f}",
                          id, jsonEscape(m.name).c_str(), static_cast<int>(m.pattern), m.metallic, m.roughness,
                          m.baseColor.x, m.baseColor.y, m.baseColor.z, m.secondColor.x, m.secondColor.y,
                          m.secondColor.z, m.patternScale, m.wear);
            out << buf << (id + 1 < lib.count() ? ",\n" : "\n");
        }
        out << "]\n";
        std::printf("Exportados %u materiales a %s\n", lib.count(), query.c_str());
        return 0;
    }
    return usage();
}
