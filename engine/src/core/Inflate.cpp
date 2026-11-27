// Implementacion propia de DEFLATE (RFC 1951) y zlib (RFC 1950).
#include "nioro/core/Inflate.h"

namespace nioro {

namespace {

struct BitReader {
    const uint8_t* data;
    size_t size;
    size_t pos = 0;
    uint32_t bitBuf = 0;
    int bitCount = 0;
    bool error = false;

    int bit() {
        if (bitCount == 0) {
            if (pos >= size) { error = true; return 0; }
            bitBuf = data[pos++];
            bitCount = 8;
        }
        int b = bitBuf & 1;
        bitBuf >>= 1;
        --bitCount;
        return b;
    }
    uint32_t bits(int n) {
        uint32_t v = 0;
        for (int i = 0; i < n; ++i) v |= static_cast<uint32_t>(bit()) << i;
        return v;
    }
    void alignByte() { bitCount = 0; }
};

// Tabla de Huffman canonica: cuenta de codigos por longitud + simbolos ordenados.
struct Huffman {
    uint16_t counts[16] = {};
    uint16_t symbols[320] = {};

    bool build(const uint8_t* lengths, int n) {
        for (int i = 0; i < 16; ++i) counts[i] = 0;
        for (int i = 0; i < n; ++i) counts[lengths[i]]++;
        counts[0] = 0;
        uint16_t offs[16];
        offs[1] = 0;
        for (int i = 1; i < 15; ++i) offs[i + 1] = offs[i] + counts[i];
        for (int i = 0; i < n; ++i)
            if (lengths[i]) symbols[offs[lengths[i]]++] = static_cast<uint16_t>(i);
        return true;
    }

    int decode(BitReader& br) const {
        int code = 0, first = 0, index = 0;
        for (int len = 1; len < 16; ++len) {
            code |= br.bit();
            int count = counts[len];
            if (code - first < count) return symbols[index + (code - first)];
            index += count;
            first += count;
            first <<= 1;
            code <<= 1;
            if (br.error) return -1;
        }
        return -1;
    }
};

const uint16_t kLenBase[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
                               35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
const uint8_t kLenExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
const uint16_t kDistBase[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
                                257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
const uint8_t kDistExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

bool inflateBlock(BitReader& br, std::vector<uint8_t>& out, const Huffman& lit, const Huffman& dist) {
    for (;;) {
        int sym = lit.decode(br);
        if (sym < 0 || br.error) return false;
        if (sym < 256) {
            out.push_back(static_cast<uint8_t>(sym));
        } else if (sym == 256) {
            return true;
        } else {
            sym -= 257;
            if (sym >= 29) return false;
            size_t len = kLenBase[sym] + br.bits(kLenExtra[sym]);
            int ds = dist.decode(br);
            if (ds < 0 || ds >= 30) return false;
            size_t d = kDistBase[ds] + br.bits(kDistExtra[ds]);
            if (d > out.size()) return false;
            size_t start = out.size() - d;
            for (size_t i = 0; i < len; ++i) out.push_back(out[start + i]);
        }
    }
}

}  // namespace

bool inflateRaw(const uint8_t* data, size_t size, std::vector<uint8_t>& out) {
    BitReader br{data, size};
    Huffman fixedLit, fixedDist;
    {
        uint8_t l[288];
        for (int i = 0; i < 144; ++i) l[i] = 8;
        for (int i = 144; i < 256; ++i) l[i] = 9;
        for (int i = 256; i < 280; ++i) l[i] = 7;
        for (int i = 280; i < 288; ++i) l[i] = 8;
        fixedLit.build(l, 288);
        uint8_t d[30];
        for (int i = 0; i < 30; ++i) d[i] = 5;
        fixedDist.build(d, 30);
    }

    int last = 0;
    do {
        last = br.bit();
        int type = static_cast<int>(br.bits(2));
        if (br.error) return false;
        if (type == 0) {  // sin comprimir
            br.alignByte();
            if (br.pos + 4 > size) return false;
            uint16_t len = static_cast<uint16_t>(data[br.pos] | (data[br.pos + 1] << 8));
            uint16_t nlen = static_cast<uint16_t>(data[br.pos + 2] | (data[br.pos + 3] << 8));
            br.pos += 4;
            if (static_cast<uint16_t>(~nlen) != len || br.pos + len > size) return false;
            out.insert(out.end(), data + br.pos, data + br.pos + len);
            br.pos += len;
        } else if (type == 1) {  // Huffman fijo
            if (!inflateBlock(br, out, fixedLit, fixedDist)) return false;
        } else if (type == 2) {  // Huffman dinamico
            int hlit = static_cast<int>(br.bits(5)) + 257;
            int hdist = static_cast<int>(br.bits(5)) + 1;
            int hclen = static_cast<int>(br.bits(4)) + 4;
            static const uint8_t order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
            uint8_t clens[19] = {};
            for (int i = 0; i < hclen; ++i) clens[order[i]] = static_cast<uint8_t>(br.bits(3));
            Huffman clh;
            clh.build(clens, 19);
            uint8_t lens[320] = {};
            int n = 0;
            while (n < hlit + hdist) {
                int sym = clh.decode(br);
                if (sym < 0 || br.error) return false;
                if (sym < 16) {
                    lens[n++] = static_cast<uint8_t>(sym);
                } else {
                    int rep = 0;
                    uint8_t val = 0;
                    if (sym == 16) {
                        if (n == 0) return false;
                        val = lens[n - 1];
                        rep = 3 + static_cast<int>(br.bits(2));
                    } else if (sym == 17) {
                        rep = 3 + static_cast<int>(br.bits(3));
                    } else {
                        rep = 11 + static_cast<int>(br.bits(7));
                    }
                    if (n + rep > hlit + hdist) return false;
                    while (rep--) lens[n++] = val;
                }
            }
            Huffman lit, dist;
            lit.build(lens, hlit);
            dist.build(lens + hlit, hdist);
            if (!inflateBlock(br, out, lit, dist)) return false;
        } else {
            return false;
        }
    } while (!last);
    return true;
}

bool inflateZlib(const uint8_t* data, size_t size, std::vector<uint8_t>& out) {
    if (size < 2) return false;
    if ((data[0] & 0x0F) != 8 || ((data[0] << 8) | data[1]) % 31 != 0) return false;
    if (data[1] & 0x20) return false;  // diccionario predefinido: no soportado
    return inflateRaw(data + 2, size - 2, out);
}

}  // namespace nioro
