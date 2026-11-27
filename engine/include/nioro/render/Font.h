// Nioro Motor Grap - Fuente de pixeles propia (con tildes, ñ, ¿ y ¡).
// Los dibujos de las letras estan en src/render/FontData.inc.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>

namespace nioro {

class PixelFont {
public:
    static constexpr int kCols = 5;      // ancho de cada letra
    static constexpr int kAdvance = 6;   // ancho + 1 de separacion
    static constexpr int kRows = 11;     // 2 filas de tildes + 7 de letra + 2 de bajantes
    static constexpr int kCapTop = 2;    // fila donde empiezan las mayusculas
    static constexpr int kCapHeight = 7;

    struct Glyph {
        uint8_t rows[kRows] = {};  // bit 4 = columna izquierda
    };

    static const PixelFont& instance();

    const Glyph& glyph(uint32_t codepoint) const;
    // Ancho del texto en "pixeles de fuente" (multiplica por size / kCapHeight).
    int advanceWidth(const std::string& utf8) const;
    // Llama a fn(columna, fila) por cada pixel encendido; fila 0 = arriba de las tildes.
    void forEachPixel(const std::string& utf8, const std::function<void(int, int)>& fn) const;

    static uint32_t decodeUtf8(const std::string& s, size_t& i);

    // Todas las letras definidas (para crear el atlas de la GPU).
    const std::unordered_map<uint32_t, Glyph>& glyphs() const { return glyphs_; }

private:
    PixelFont();
    void compose(uint32_t cp, uint32_t base, const char* mark0, const char* mark1, bool upper);
    std::unordered_map<uint32_t, Glyph> glyphs_;
    Glyph unknown_;
};

}  // namespace nioro
