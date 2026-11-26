// Nioro Motor Grap - Guardado de imagenes PNG (sin dependencias externas).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace nioro {

// Guarda una imagen RGBA de 8 bits. Si flipY es true invierte las filas
// (OpenGL lee los pixeles de abajo hacia arriba).
bool writePng(const std::string& path, int width, int height, const std::vector<uint8_t>& rgba, bool flipY);

}  // namespace nioro
