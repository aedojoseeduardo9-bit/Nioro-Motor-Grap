// Nioro Motor Grap - Guardado de imagenes PNG (sin dependencias externas).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace nioro {

// Guarda una imagen RGBA de 8 bits. Si flipY es true invierte las filas
// (OpenGL lee los pixeles de abajo hacia arriba).
struct Image {
    int width = 0, height = 0;
    std::vector<uint8_t> rgba;  // 4 bytes por pixel, fila 0 = arriba
};

// Decodifica un PNG (todos los tipos de color, 1-16 bits, entrelazado incluido).
// Implementacion propia. Devuelve false y escribe el motivo en error si falla.
bool decodePng(const uint8_t* data, size_t size, Image& out, std::string* error = nullptr);

bool writePng(const std::string& path, int width, int height, const std::vector<uint8_t>& rgba, bool flipY);

}  // namespace nioro
