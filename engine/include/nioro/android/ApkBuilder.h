// Nioro Motor Grap - Compilador de APK propio.
// Toma un APK plantilla (el reproductor del motor ya compilado), le pone tu juego,
// cambia el nombre y el identificador de la app, y lo firma (APK Signature Scheme v2).
// Todo escrito desde cero: lector/escritor ZIP, manifiesto binario, SHA-256 y RSA.
#pragma once

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace nioro {

constexpr const char* kApkTemplateId = "com.nioro.plantilla";
constexpr const char* kApkTemplateLabel = "NioroPlantilla";

struct ApkOptions {
    std::string appId;        // p. ej. com.nioro.mijuego
    std::string appName;      // nombre visible
    // Archivos del juego: ruta relativa (main.js, img/pip.png...) y contenido.
    std::vector<std::pair<std::string, std::vector<uint8_t>>> gameFiles;
};

bool buildApk(const std::vector<uint8_t>& templateApk, const ApkOptions& options, std::vector<uint8_t>& out,
              std::string& error);

// "Mi Juego!" -> "com.nioro.mijuego"
std::string makeAppId(const std::string& name);

// Utilidades expuestas para las pruebas.
bool rewriteManifest(const std::vector<uint8_t>& axml, const std::vector<std::pair<std::string, std::string>>& replace,
                     bool prefixMatchFirst, std::vector<uint8_t>& out);
std::vector<uint8_t> signApkV2(const std::vector<uint8_t>& unsignedZip);

}  // namespace nioro
