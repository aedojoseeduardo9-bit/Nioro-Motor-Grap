// Nioro Motor Grap - Descompresor DEFLATE / zlib propio (para PNG y otros formatos).
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace nioro {

// Descomprime datos DEFLATE "crudos". Devuelve false si estan corruptos.
bool inflateRaw(const uint8_t* data, size_t size, std::vector<uint8_t>& out);
// Descomprime datos con cabecera zlib (como los de PNG).
bool inflateZlib(const uint8_t* data, size_t size, std::vector<uint8_t>& out);

}  // namespace nioro
