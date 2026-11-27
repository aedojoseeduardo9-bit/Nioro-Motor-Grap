#include "nioro/render/Font.h"

#include <sstream>
#include <string>

namespace nioro {

namespace {
const char* kFontData =
#include "FontData.inc"
    ;

uint8_t rowBits(const std::string& r) {
    uint8_t b = 0;
    for (int c = 0; c < PixelFont::kCols && c < static_cast<int>(r.size()); ++c)
        if (r[c] == '#') b |= static_cast<uint8_t>(1 << (PixelFont::kCols - 1 - c));
    return b;
}
}  // namespace

uint32_t PixelFont::decodeUtf8(const std::string& s, size_t& i) {
    unsigned char c = static_cast<unsigned char>(s[i]);
    auto cont = [&](size_t k) -> uint32_t {
        return k < s.size() ? (static_cast<unsigned char>(s[k]) & 0x3F) : 0;
    };
    if (c < 0x80) { i += 1; return c; }
    if ((c >> 5) == 0x6) { uint32_t cp = ((c & 0x1F) << 6) | cont(i + 1); i += 2; return cp; }
    if ((c >> 4) == 0xE) { uint32_t cp = ((c & 0x0F) << 12) | (cont(i + 1) << 6) | cont(i + 2); i += 3; return cp; }
    if ((c >> 3) == 0x1E) {
        uint32_t cp = ((c & 0x07) << 18) | (cont(i + 1) << 12) | (cont(i + 2) << 6) | cont(i + 3);
        i += 4;
        return cp;
    }
    i += 1;
    return '?';
}

PixelFont::PixelFont() {
    std::istringstream in(kFontData);
    std::string line;
    Glyph* cur = nullptr;
    int row = 0;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() >= 2 && line[0] == '@') {
            size_t i = 1;
            uint32_t cp = decodeUtf8(line, i);
            cur = &glyphs_[cp];
            row = 0;
            continue;
        }
        if (cur && !line.empty() && row < 9) cur->rows[kCapTop + row++] = rowBits(line);
    }
    glyphs_[' '] = Glyph{};

    // Letras con tilde: se arman con la letra base + la marca.
    const char* acute[2] = {"...#.", "..#.."};
    const char* grave[2] = {".#...", "..#.."};
    const char* diaer[2] = {".....", ".#.#."};
    const char* circ[2] = {"..#..", ".#.#."};
    const char* tilde[2] = {".##.#", "#.##."};
    struct V { uint32_t lower; char base; const char** mark; };
    const V vowels[] = {
        {0xE1, 'a', acute}, {0xE9, 'e', acute}, {0xED, 'i', acute}, {0xF3, 'o', acute}, {0xFA, 'u', acute},
        {0xE0, 'a', grave}, {0xE8, 'e', grave}, {0xEC, 'i', grave}, {0xF2, 'o', grave}, {0xF9, 'u', grave},
        {0xE4, 'a', diaer}, {0xEB, 'e', diaer}, {0xEF, 'i', diaer}, {0xF6, 'o', diaer}, {0xFC, 'u', diaer},
        {0xE2, 'a', circ},  {0xEA, 'e', circ},  {0xEE, 'i', circ},  {0xF4, 'o', circ},  {0xFB, 'u', circ},
        {0xF1, 'n', tilde},
    };
    for (const V& v : vowels) {
        uint32_t lowerBase = v.base == 'i' ? 0x131 : static_cast<uint32_t>(v.base);  // i sin punto
        compose(v.lower, lowerBase, v.mark[0], v.mark[1], false);
        compose(v.lower - 0x20, static_cast<uint32_t>(v.base - 32), v.mark[0], v.mark[1], true);
    }
    // ç / Ç: c + cedilla debajo.
    for (uint32_t cp : {0xE7u, 0xC7u}) {
        Glyph g = glyph(cp == 0xE7 ? 'c' : 'C');
        g.rows[kCapTop + 7] = rowBits("..#..");
        g.rows[kCapTop + 8] = rowBits(".##..");
        glyphs_[cp] = g;
    }
    unknown_ = glyphs_['?'];
}

void PixelFont::compose(uint32_t cp, uint32_t base, const char* mark0, const char* mark1, bool upper) {
    Glyph g = glyph(base);
    // Mayusculas: tilde en las 2 filas de encima. Minusculas: una fila mas arriba de lo
    // normal para dejar un hueco entre la tilde y la letra.
    int r = upper ? 0 : kCapTop - 1;
    if (!upper) g.rows[kCapTop + 1] = 0;
    g.rows[r] = rowBits(mark0);
    g.rows[r + 1] = rowBits(mark1);
    glyphs_[cp] = g;
}

const PixelFont& PixelFont::instance() {
    static PixelFont font;
    return font;
}

const PixelFont::Glyph& PixelFont::glyph(uint32_t cp) const {
    auto it = glyphs_.find(cp);
    return it != glyphs_.end() ? it->second : unknown_;
}

int PixelFont::advanceWidth(const std::string& s) const {
    int w = 0, best = 0;
    for (size_t i = 0; i < s.size();) {
        uint32_t cp = decodeUtf8(s, i);
        if (cp == '\n') { best = w > best ? w : best; w = 0; continue; }
        w += kAdvance;
    }
    best = w > best ? w : best;
    return best > 0 ? best - 1 : 0;
}

void PixelFont::forEachPixel(const std::string& s, const std::function<void(int, int)>& fn) const {
    int x = 0, y = 0;
    for (size_t i = 0; i < s.size();) {
        uint32_t cp = decodeUtf8(s, i);
        if (cp == '\n') { x = 0; y += kRows + 1; continue; }
        const Glyph& g = glyph(cp);
        for (int r = 0; r < kRows; ++r)
            for (int c = 0; c < kCols; ++c)
                if (g.rows[r] & (1 << (kCols - 1 - c))) fn(x + c, y + r);
        x += kAdvance;
    }
}

}  // namespace nioro
