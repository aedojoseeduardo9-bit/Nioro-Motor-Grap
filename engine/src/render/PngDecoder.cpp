// Decodificador PNG propio de Nioro Motor Grap.
#include <cstring>

#include "nioro/core/Inflate.h"
#include "nioro/render/Image.h"

namespace nioro {

namespace {

uint32_t be32(const uint8_t* p) { return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | p[3]; }

uint8_t paeth(int a, int b, int c) {
    int p = a + b - c;
    int pa = p > a ? p - a : a - p, pb = p > b ? p - b : b - p, pc = p > c ? p - c : c - p;
    if (pa <= pb && pa <= pc) return static_cast<uint8_t>(a);
    if (pb <= pc) return static_cast<uint8_t>(b);
    return static_cast<uint8_t>(c);
}

// Deshace los filtros de una imagen (o de una pasada de Adam7).
bool unfilter(const uint8_t* in, size_t inSize, int w, int h, int bpp, size_t stride, std::vector<uint8_t>& out) {
    out.assign(stride * h, 0);
    if (inSize < (stride + 1) * h) return false;
    for (int y = 0; y < h; ++y) {
        int f = in[y * (stride + 1)];
        const uint8_t* src = in + y * (stride + 1) + 1;
        uint8_t* dst = out.data() + y * stride;
        const uint8_t* up = y > 0 ? out.data() + (y - 1) * stride : nullptr;
        for (size_t x = 0; x < stride; ++x) {
            int a = x >= size_t(bpp) ? dst[x - bpp] : 0;
            int b = up ? up[x] : 0;
            int c = (up && x >= size_t(bpp)) ? up[x - bpp] : 0;
            int v = src[x];
            switch (f) {
                case 0: break;
                case 1: v += a; break;
                case 2: v += b; break;
                case 3: v += (a + b) / 2; break;
                case 4: v += paeth(a, b, c); break;
                default: return false;
            }
            dst[x] = static_cast<uint8_t>(v);
        }
    }
    (void)w;
    return true;
}

struct Info {
    int width, height, depth, colorType, channels;
    std::vector<uint8_t> palette;  // RGBA
    bool hasTrnsKey = false;
    uint16_t trns[3] = {};
};

// Lee la muestra numero i de una fila (para profundidades 1, 2, 4, 8, 16).
uint16_t sample(const uint8_t* row, int i, int depth) {
    switch (depth) {
        case 8: return row[i];
        case 16: return static_cast<uint16_t>((row[i * 2] << 8) | row[i * 2 + 1]);
        default: {
            int perByte = 8 / depth;
            int byte = row[i / perByte];
            int shift = 8 - depth * (i % perByte + 1);
            return static_cast<uint16_t>((byte >> shift) & ((1 << depth) - 1));
        }
    }
}

void toRgba(const Info& in, const uint8_t* row, int x, uint8_t* px) {
    int d = in.depth;
    auto to8 = [d](uint16_t v) -> uint8_t {
        if (d == 16) return static_cast<uint8_t>(v >> 8);
        if (d == 8) return static_cast<uint8_t>(v);
        return static_cast<uint8_t>(v * 255 / ((1 << d) - 1));
    };
    switch (in.colorType) {
        case 0: {  // gris
            uint16_t g = sample(row, x, d);
            px[0] = px[1] = px[2] = to8(g);
            px[3] = (in.hasTrnsKey && g == in.trns[0]) ? 0 : 255;
            break;
        }
        case 2: {  // RGB
            uint16_t r = sample(row, x * 3, d), g = sample(row, x * 3 + 1, d), b = sample(row, x * 3 + 2, d);
            px[0] = to8(r); px[1] = to8(g); px[2] = to8(b);
            px[3] = (in.hasTrnsKey && r == in.trns[0] && g == in.trns[1] && b == in.trns[2]) ? 0 : 255;
            break;
        }
        case 3: {  // paleta
            size_t idx = sample(row, x, d);
            if (idx * 4 + 3 < in.palette.size()) std::memcpy(px, &in.palette[idx * 4], 4);
            else px[0] = px[1] = px[2] = 0, px[3] = 255;
            break;
        }
        case 4: {  // gris + alfa
            px[0] = px[1] = px[2] = to8(sample(row, x * 2, d));
            px[3] = to8(sample(row, x * 2 + 1, d));
            break;
        }
        case 6: {  // RGBA
            for (int c = 0; c < 4; ++c) px[c] = to8(sample(row, x * 4 + c, d));
            break;
        }
    }
}

bool fail(std::string* error, const char* msg) {
    if (error) *error = msg;
    return false;
}

}  // namespace

bool decodePng(const uint8_t* data, size_t size, Image& out, std::string* error) {
    static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    if (size < 8 || std::memcmp(data, sig, 8) != 0) return fail(error, "no es un PNG");

    Info info{};
    int interlace = 0;
    std::vector<uint8_t> idat;
    size_t pos = 8;
    bool gotHeader = false;
    while (pos + 8 <= size) {
        uint32_t len = be32(data + pos);
        const uint8_t* type = data + pos + 4;
        const uint8_t* body = data + pos + 8;
        if (pos + 12 + size_t(len) > size) return fail(error, "PNG cortado");
        if (!std::memcmp(type, "IHDR", 4)) {
            info.width = static_cast<int>(be32(body));
            info.height = static_cast<int>(be32(body + 4));
            info.depth = body[8];
            info.colorType = body[9];
            interlace = body[12];
            gotHeader = true;
        } else if (!std::memcmp(type, "PLTE", 4)) {
            info.palette.clear();
            for (uint32_t i = 0; i + 2 < len; i += 3) info.palette.insert(info.palette.end(), {body[i], body[i + 1], body[i + 2], 255});
        } else if (!std::memcmp(type, "tRNS", 4)) {
            if (info.colorType == 3) {
                for (uint32_t i = 0; i < len && i * 4 + 3 < info.palette.size(); ++i) info.palette[i * 4 + 3] = body[i];
            } else if (info.colorType == 0 && len >= 2) {
                info.hasTrnsKey = true;
                info.trns[0] = static_cast<uint16_t>((body[0] << 8) | body[1]);
            } else if (info.colorType == 2 && len >= 6) {
                info.hasTrnsKey = true;
                for (int c = 0; c < 3; ++c) info.trns[c] = static_cast<uint16_t>((body[c * 2] << 8) | body[c * 2 + 1]);
            }
        } else if (!std::memcmp(type, "IDAT", 4)) {
            idat.insert(idat.end(), body, body + len);
        } else if (!std::memcmp(type, "IEND", 4)) {
            break;
        }
        pos += 12 + len;
    }
    if (!gotHeader || info.width <= 0 || info.height <= 0) return fail(error, "PNG sin cabecera");
    if (info.width > 16384 || info.height > 16384) return fail(error, "imagen demasiado grande");
    switch (info.colorType) {
        case 0: info.channels = 1; break;
        case 2: info.channels = 3; break;
        case 3: info.channels = 1; break;
        case 4: info.channels = 2; break;
        case 6: info.channels = 4; break;
        default: return fail(error, "tipo de color PNG desconocido");
    }

    std::vector<uint8_t> raw;
    if (!inflateZlib(idat.data(), idat.size(), raw)) return fail(error, "datos PNG corruptos");

    int bitsPerPixel = info.channels * info.depth;
    int bpp = bitsPerPixel >= 8 ? bitsPerPixel / 8 : 1;
    out.width = info.width;
    out.height = info.height;
    out.rgba.assign(size_t(info.width) * info.height * 4, 0);

    auto decodePass = [&](const uint8_t* src, size_t srcSize, int pw, int ph, int x0, int y0, int dx, int dy) -> size_t {
        if (pw == 0 || ph == 0) return 0;
        size_t stride = (size_t(pw) * bitsPerPixel + 7) / 8;
        std::vector<uint8_t> pix;
        if (!unfilter(src, srcSize, pw, ph, bpp, stride, pix)) return size_t(-1);
        for (int y = 0; y < ph; ++y)
            for (int x = 0; x < pw; ++x) {
                int ox = x0 + x * dx, oy = y0 + y * dy;
                toRgba(info, pix.data() + y * stride, x, &out.rgba[(size_t(oy) * info.width + ox) * 4]);
            }
        return (stride + 1) * ph;
    };

    if (interlace == 0) {
        if (decodePass(raw.data(), raw.size(), info.width, info.height, 0, 0, 1, 1) == size_t(-1))
            return fail(error, "filtro PNG invalido");
    } else {
        static const int sx[7] = {0, 4, 0, 2, 0, 1, 0}, sy[7] = {0, 0, 4, 0, 2, 0, 1};
        static const int dx[7] = {8, 8, 4, 4, 2, 2, 1}, dy[7] = {8, 8, 8, 4, 4, 2, 2};
        size_t off = 0;
        for (int p = 0; p < 7; ++p) {
            int pw = (info.width - sx[p] + dx[p] - 1) / dx[p];
            int ph = (info.height - sy[p] + dy[p] - 1) / dy[p];
            if (pw <= 0 || ph <= 0) continue;
            size_t used = decodePass(raw.data() + off, raw.size() - off, pw, ph, sx[p], sy[p], dx[p], dy[p]);
            if (used == size_t(-1)) return fail(error, "filtro PNG invalido");
            off += used;
        }
    }
    return true;
}

}  // namespace nioro
