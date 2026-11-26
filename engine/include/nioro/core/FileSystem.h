// Nioro Motor Grap - Acceso a archivos del juego.
// En PC se leen del disco; en Android desde los assets del APK.
// Cada plataforma puede instalar su propio lector con setReader().
#pragma once

#include <functional>
#include <optional>
#include <string>

namespace nioro::fs {

using Reader = std::function<std::optional<std::string>(const std::string& path)>;

// Instala el lector de archivos de la plataforma (por defecto: disco).
void setReader(Reader reader);

// Lee un archivo completo. Devuelve std::nullopt si no existe.
std::optional<std::string> readFile(const std::string& path);

// Une dos rutas con '/'.
std::string join(const std::string& a, const std::string& b);

}  // namespace nioro::fs
