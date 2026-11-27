// nioro-apk: compila un APK desde una plantilla y la carpeta de un juego, sin Android Studio.
//   nioro-apk <plantilla.apk> <carpeta-del-juego> <salida.apk> [--name "Mi Juego"] [--id com.nioro.mijuego]
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#include "nioro/android/ApkBuilder.h"

namespace fs = std::filesystem;

static std::vector<uint8_t> readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

int main(int argc, char** argv) {
    if (argc < 4) {
        std::puts("Uso: nioro-apk <plantilla.apk> <carpeta-del-juego> <salida.apk> [--name N] [--id ID]");
        return 1;
    }
    nioro::ApkOptions opt;
    fs::path game = argv[2];
    opt.appName = game.filename().string();
    for (int i = 4; i + 1 < argc; ++i) {
        std::string a = argv[i];
        if (a == "--name") opt.appName = argv[++i];
        else if (a == "--id") opt.appId = argv[++i];
    }
    if (opt.appId.empty()) opt.appId = nioro::makeAppId(opt.appName);
    for (auto& e : fs::recursive_directory_iterator(game)) {
        if (!e.is_regular_file()) continue;
        std::string rel = fs::relative(e.path(), game).generic_string();
        if (rel.empty() || rel[0] == '.') continue;
        opt.gameFiles.emplace_back(rel, readAll(e.path()));
    }
    std::vector<uint8_t> apk;
    std::string err;
    if (!nioro::buildApk(readAll(argv[1]), opt, apk, err)) {
        std::fprintf(stderr, "Error: %s\n", err.c_str());
        return 1;
    }
    std::ofstream(argv[3], std::ios::binary).write(reinterpret_cast<const char*>(apk.data()), static_cast<std::streamsize>(apk.size()));
    std::printf("APK listo: %s (%s, %s, %zu bytes)\n", argv[3], opt.appName.c_str(), opt.appId.c_str(), apk.size());
    return 0;
}
