#include "nioro/render/Overlay.h"

#include <algorithm>
#include <cmath>

#include "nioro/core/Log.h"
#include "nioro/render/Font.h"

namespace nioro {

namespace {
const char* kVs = R"(#version 300 es
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec4 aColor;
layout(location = 3) in vec2 aLocal;
layout(location = 4) in vec4 aShape;
layout(location = 5) in vec4 aExtra;
uniform vec2 uScreen;
out vec2 vUV;
out vec4 vColor;
out vec2 vLocal;
flat out vec4 vShape;
flat out vec4 vExtra;
void main() {
    vUV = aUV;
    vColor = aColor;
    vLocal = aLocal;
    vShape = aShape;
    vExtra = aExtra;
    vec2 ndc = vec2(aPos.x / uScreen.x * 2.0 - 1.0, 1.0 - aPos.y / uScreen.y * 2.0);
    gl_Position = vec4(ndc, 0.0, 1.0);
}
)";
// Formas suaves: cada pixel calcula su distancia al borde de la forma y se difumina medio pixel.
// tipo (vExtra.x): 0 imagen/letra de pixeles, 1 caja redondeada, 2 anillo/arco, 3 linea,
// 4 halo, 5 letra de la fuente lineal (sus trazos estan en uSegs), 6 triangulo.
const char* kFs = R"(#version 300 es
precision highp float;
in vec2 vUV;
in vec4 vColor;
in vec2 vLocal;
flat in vec4 vShape;
flat in vec4 vExtra;
uniform sampler2D uTexture;
uniform sampler2D uSegs;
out vec4 fragColor;
float sdBox(vec2 p, vec2 b, float r) {
    vec2 q = abs(p) - b + vec2(r);
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}
float sdTri(vec2 p, vec2 p0, vec2 p1, vec2 p2) {
    vec2 e0 = p1 - p0, e1 = p2 - p1, e2 = p0 - p2;
    vec2 v0 = p - p0, v1 = p - p1, v2 = p - p2;
    vec2 q0 = v0 - e0 * clamp(dot(v0, e0) / dot(e0, e0), 0.0, 1.0);
    vec2 q1 = v1 - e1 * clamp(dot(v1, e1) / dot(e1, e1), 0.0, 1.0);
    vec2 q2 = v2 - e2 * clamp(dot(v2, e2) / dot(e2, e2), 0.0, 1.0);
    float s = sign(e0.x * e2.y - e0.y * e2.x);
    vec2 d = min(min(vec2(dot(q0, q0), s * (v0.x * e0.y - v0.y * e0.x)),
                     vec2(dot(q1, q1), s * (v1.x * e1.y - v1.y * e1.x))),
                     vec2(dot(q2, q2), s * (v2.x * e2.y - v2.y * e2.x)));
    return -sqrt(d.x) * sign(d.y);
}
float sdSeg(vec2 p, vec2 a, vec2 b) {
    vec2 pa = p - a, ba = b - a;
    float h = clamp(dot(pa, ba) / max(dot(ba, ba), 1e-6), 0.0, 1.0);
    return length(pa - ba * h);
}
void main() {
    float k = vExtra.x;
    if (k < 0.5) { fragColor = texture(uTexture, vUV) * vColor; return; }
    float d;
    if (k < 1.5) {
        d = sdBox(vLocal, vShape.xy, vShape.z);
        if (vShape.w > 0.0) d = abs(d + vShape.w * 0.5) - vShape.w * 0.5;
    } else if (k < 2.5) {
        float r = length(vLocal);
        d = abs(r - vShape.x) - vShape.y * 0.5;
        if (vShape.w < 6.2831) {
            float a = mod(atan(vLocal.x, -vLocal.y) - vShape.z, 6.2831853);
            if (a > vShape.w) {
                float a0 = vShape.z, a1 = vShape.z + vShape.w;
                vec2 p0 = vec2(sin(a0), -cos(a0)) * vShape.x;
                vec2 p1 = vec2(sin(a1), -cos(a1)) * vShape.x;
                d = min(length(vLocal - p0), length(vLocal - p1)) - vShape.y * 0.5;
            }
        }
    } else if (k < 3.5) {
        d = sdSeg(vLocal, vShape.xy, vShape.zw) - vExtra.y * 0.5;
    } else if (k < 4.5) {
        float t = 1.0 - clamp(length(vLocal) / vShape.x, 0.0, 1.0);
        fragColor = vec4(vColor.rgb, vColor.a * t * t);
        return;
    } else if (k > 5.5) {
        d = sdTri(vLocal, vShape.xy, vShape.zw, vExtra.yz) - vExtra.w;
    } else {
        int start = int(vShape.x + 0.5);
        int count = int(vShape.y + 0.5);
        float m = 1e5;
        for (int i = 0; i < 64; ++i) {
            if (i >= count) break;
            int j = start + i;
            vec4 s = texelFetch(uSegs, ivec2(j % 256, j / 256), 0);
            m = min(m, sdSeg(vLocal, s.xy, s.zw));
        }
        d = m - vShape.z;
    }
    float w = max(fwidth(d), 1e-4);
    float alpha = clamp(0.5 - d / w, 0.0, 1.0);
    fragColor = vec4(vColor.rgb, vColor.a * alpha);
}
)";
constexpr int kFloats = 18;
}  // namespace

namespace {
constexpr int kCellW = PixelFont::kCols + 2, kCellH = PixelFont::kRows + 2, kAtlasCols = 32;
constexpr int kSegTexW = 256;
}

void Overlay::buildAtlas() {
    const auto& glyphs = PixelFont::instance().glyphs();
    int count = static_cast<int>(glyphs.size()) + 1;
    int rows = (count + kAtlasCols - 1) / kAtlasCols;
    atlasW_ = kAtlasCols * kCellW;
    atlasH_ = rows * kCellH;
    std::vector<uint8_t> px(size_t(atlasW_) * atlasH_ * 4, 0);
    int i = 0;
    for (const auto& kv : glyphs) {
        int cx = (i % kAtlasCols) * kCellW + 1, cy = (i / kAtlasCols) * kCellH + 1;
        for (int r = 0; r < PixelFont::kRows; ++r)
            for (int c = 0; c < PixelFont::kCols; ++c)
                if (kv.second.rows[r] & (1 << (PixelFont::kCols - 1 - c))) {
                    uint8_t* p = &px[(size_t(cy + r) * atlasW_ + cx + c) * 4];
                    p[0] = p[1] = p[2] = p[3] = 255;
                }
        atlasIndex_[kv.first] = i++;
    }
    glGenTextures(1, &atlas_);
    glBindTexture(GL_TEXTURE_2D, atlas_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, atlasW_, atlasH_, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

// Numeros y signos de la fuente lineal dibujados con curvas (en la rejilla de la fuente: x 0.5..4.5,
// mayusculas de y 2.5 a 8.5). Devuelve true si la letra tiene su dibujo propio (y borra los trazos
// automaticos desde [start]).
static bool curvedGlyph(uint32_t cp, std::vector<float>& data, int start) {
    const char* known = "0123456789:.,%-+/";
    bool ok = cp == 0xB0 || cp == 0xB7;  // ° ·
    for (const char* k = known; *k; ++k) if (cp == static_cast<uint32_t>(*k)) ok = true;
    if (!ok) return false;
    data.resize(size_t(start) * 4);
    auto seg = [&](float x0, float y0, float x1, float y1) { data.insert(data.end(), {x0, y0, x1, y1}); };
    // punto: un anillo diminuto, asi crece con el grosor y no queda perdido en la fuente fina
    // punto redondo: un trazo de largo 0 (circulo) mas un anillo de 12 lados que lo agranda
    auto dot = [&](float x, float y) {
        const float r = 0.2f;
        seg(x, y, x, y);
        for (int i = 0; i < 12; ++i) {
            float a0 = i * 0.5235988f, a1 = (i + 1) * 0.5235988f;
            seg(x + std::cos(a0) * r, y + std::sin(a0) * r, x + std::cos(a1) * r, y + std::sin(a1) * r);
        }
    };
    // arco de elipse; angulos en grados: 0 derecha, 90 abajo (como la pantalla)
    auto arc = [&](float cx, float cy, float rx, float ry, float a0, float a1) {
        int n = std::max(2, static_cast<int>(std::fabs(a1 - a0) / 15.0f));
        float px = 0, py = 0;
        for (int i = 0; i <= n; ++i) {
            float a = (a0 + (a1 - a0) * i / n) * 3.14159265f / 180.0f;
            float x = cx + std::cos(a) * rx, y = cy + std::sin(a) * ry;
            if (i > 0) seg(px, py, x, y);
            px = x;
            py = y;
        }
    };
    switch (cp) {
        case '0': arc(2.5f, 5.5f, 2.0f, 3.0f, 0, 360); break;
        case '1': seg(2.6f, 2.5f, 2.6f, 8.5f); seg(1.2f, 3.7f, 2.6f, 2.5f); break;
        case '2':
            arc(2.5f, 4.35f, 1.95f, 1.85f, 200, 395);
            seg(2.5f + 1.95f * 0.819f, 4.35f + 1.85f * 0.574f, 0.55f, 8.5f);
            seg(0.55f, 8.5f, 4.5f, 8.5f);
            break;
        case '3':
            arc(2.45f, 4.0f, 1.65f, 1.5f, 205, 450);
            arc(2.45f, 7.0f, 1.95f, 1.5f, 270, 515);
            break;
        case '4': seg(3.5f, 2.5f, 0.5f, 6.7f); seg(0.5f, 6.7f, 4.6f, 6.7f); seg(3.5f, 2.5f, 3.5f, 8.5f); break;
        case '5':
            seg(4.3f, 2.5f, 1.05f, 2.5f);
            seg(1.05f, 2.5f, 0.85f, 5.35f);
            arc(2.45f, 6.75f, 1.95f, 1.75f, 232, 515);
            break;
        case '6':
            arc(2.5f, 6.75f, 1.95f, 1.75f, 0, 360);
            arc(4.35f, 6.75f, 3.85f, 4.3f, 180, 252);
            break;
        case '7': seg(0.5f, 2.5f, 4.5f, 2.5f); seg(4.5f, 2.5f, 1.7f, 8.5f); break;
        case '8':
            arc(2.5f, 4.05f, 1.6f, 1.55f, 0, 360);
            arc(2.5f, 7.05f, 1.95f, 1.45f, 0, 360);
            break;
        case '9':
            arc(2.5f, 4.25f, 1.95f, 1.75f, 0, 360);
            arc(0.65f, 4.25f, 3.85f, 4.3f, 0, 72);
            break;
        case ':': dot(2.5f, 4.4f); dot(2.5f, 7.9f); break;
        case '.': dot(2.5f, 8.4f); break;
        case ',': seg(2.6f, 8.2f, 2.0f, 9.7f); break;
        case '%':
            arc(1.25f, 3.4f, 0.75f, 0.85f, 0, 360);
            arc(3.75f, 7.6f, 0.75f, 0.85f, 0, 360);
            seg(4.2f, 2.6f, 0.8f, 8.4f);
            break;
        case '-': seg(1.0f, 5.6f, 4.0f, 5.6f); break;
        case '+': seg(0.8f, 5.6f, 4.2f, 5.6f); seg(2.5f, 3.9f, 2.5f, 7.3f); break;
        case '/': seg(4.2f, 2.5f, 0.8f, 8.5f); break;
        case 0xB0: arc(2.3f, 3.4f, 1.0f, 1.0f, 0, 360); break;  // °
        default: dot(2.5f, 5.6f); break;                          // ·
    }
    return true;
}

// La fuente lineal sale de la misma fuente de pixeles: se unen los centros de los pixeles vecinos
// (en horizontal, vertical y diagonal) en trazos lo mas largos posible. Asi cada letra conserva su
// dibujo (con tildes y ñ) pero se dibuja con lineas suaves del grosor que se quiera.
void Overlay::buildStrokes() {
    const auto& glyphs = PixelFont::instance().glyphs();
    constexpr int C = PixelFont::kCols, R = PixelFont::kRows;
    std::vector<float> data;
    int most = 0;
    for (const auto& kv : glyphs) {
        const PixelFont::Glyph& g = kv.second;
        auto on = [&](int c, int r) {
            return c >= 0 && c < C && r >= 0 && r < R && (g.rows[r] & (1 << (C - 1 - c)));
        };
        // enlace de (c, r) con su vecino en la direccion (dx, dy); las diagonales solo si no hay esquina
        auto link = [&](int c, int r, int dx, int dy) {
            if (!on(c, r) || !on(c + dx, r + dy)) return false;
            if (dx != 0 && dy != 0 && (on(c + dx, r) || on(c, r + dy))) return false;
            return true;
        };
        Strokes s;
        s.start = static_cast<int>(data.size() / 4);
        auto add = [&](float c0, float r0, float c1, float r1) {
            data.insert(data.end(), {c0 + 0.5f, r0 + 0.5f, c1 + 0.5f, r1 + 0.5f});
        };
        const int dirs[4][2] = {{1, 0}, {0, 1}, {1, 1}, {-1, 1}};
        for (const auto& d : dirs) {
            for (int r = 0; r < R; ++r)
                for (int c = 0; c < C; ++c) {
                    // empieza un trazo donde hay enlace hacia delante y no hacia atras
                    if (!link(c, r, d[0], d[1]) || link(c - d[0], r - d[1], d[0], d[1])) continue;
                    int ec = c, er = r;
                    while (link(ec, er, d[0], d[1])) { ec += d[0]; er += d[1]; }
                    add(float(c), float(r), float(ec), float(er));
                }
        }
        // pixeles sueltos (puntos de la i, tildes, puntos): un punto redondo
        for (int r = 0; r < R; ++r)
            for (int c = 0; c < C; ++c) {
                if (!on(c, r)) continue;
                bool any = false;
                for (const auto& d : dirs)
                    if (link(c, r, d[0], d[1]) || link(c - d[0], r - d[1], d[0], d[1])) any = true;
                if (!any) add(float(c), float(r), float(c), float(r));
            }
        // numeros y signos: trazos curvos dibujados a mano (los numeros grandes y finos de Nioro Box)
        if (curvedGlyph(kv.first, data, s.start)) {
            // curvedGlyph ya puso sus trazos en lugar de los automaticos
        }
        s.count = static_cast<int>(data.size() / 4) - s.start;
        s.x0 = float(C);
        s.x1 = 0;
        for (int k = s.start; k < s.start + s.count; ++k) {
            s.x0 = std::min({s.x0, data[k * 4], data[k * 4 + 2]});
            s.x1 = std::max({s.x1, data[k * 4], data[k * 4 + 2]});
        }
        if (s.count == 0) s.x0 = s.x1 = 0;
        most = std::max(most, s.count);
        strokes_[kv.first] = s;
    }
    if (most > 64) NIORO_WARN("Fuente lineal: una letra tiene " + std::to_string(most) + " trazos (maximo 64)");
    int n = static_cast<int>(data.size() / 4);
    int h = std::max(1, (n + kSegTexW - 1) / kSegTexW);
    data.resize(size_t(kSegTexW) * h * 4, 0.0f);
    glGenTextures(1, &strokeTex_);
    glBindTexture(GL_TEXTURE_2D, strokeTex_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, kSegTexW, h, 0, GL_RGBA, GL_FLOAT, data.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

bool Overlay::init(GLuint whiteTexture) {
    white_ = whiteTexture;
    buildAtlas();
    buildStrokes();
    if (!shader_.compile(kVs, kFs)) return false;
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    const int sizes[6] = {2, 2, 4, 2, 4, 4};
    int off = 0;
    for (int i = 0; i < 6; ++i) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, sizes[i], GL_FLOAT, GL_FALSE, kFloats * sizeof(float),
                              reinterpret_cast<void*>(static_cast<size_t>(off) * sizeof(float)));
        off += sizes[i];
    }
    glBindVertexArray(0);
    return true;
}

void Overlay::clear() {
    verts_.clear();
    batches_.clear();
}

void Overlay::useTexture(GLuint tex) {
    size_t n = verts_.size() / kFloats;
    if (batches_.empty() || batches_.back().texture != tex) batches_.push_back({tex, n, 0});
}

void Overlay::vertex(float x, float y, float u, float v, const Color& c) {
    verts_.insert(verts_.end(), {x, y, u, v, c.r, c.g, c.b, c.a, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
    batches_.back().count++;
}

void Overlay::shapeVertex(float x, float y, const Color& c, float lx, float ly, const float* s, const float* e) {
    verts_.insert(verts_.end(), {x, y, 0, 0, c.r, c.g, c.b, c.a, lx, ly, s[0], s[1], s[2], s[3], e[0], e[1], e[2], e[3]});
    batches_.back().count++;
}

void Overlay::shapeQuad(float x0, float y0, float x1, float y1, const Color& top, const Color& bottom, float lx0,
                        float ly0, float lx1, float ly1, const float* s, const float* e) {
    useTexture(white_);
    shapeVertex(x0, y0, top, lx0, ly0, s, e);
    shapeVertex(x1, y0, top, lx1, ly0, s, e);
    shapeVertex(x1, y1, bottom, lx1, ly1, s, e);
    shapeVertex(x0, y0, top, lx0, ly0, s, e);
    shapeVertex(x1, y1, bottom, lx1, ly1, s, e);
    shapeVertex(x0, y1, bottom, lx0, ly1, s, e);
}

void Overlay::rect(float x, float y, float w, float h, const Color& c) {
    image(white_, x, y, w, h, c);
}

void Overlay::image(GLuint texture, float x, float y, float w, float h, const Color& c, float u0, float v0, float u1,
                    float v1) {
    useTexture(texture);
    float x1 = x + w, y1 = y + h;
    vertex(x, y, u0, v0, c); vertex(x1, y, u1, v0, c); vertex(x1, y1, u1, v1, c);
    vertex(x, y, u0, v0, c); vertex(x1, y1, u1, v1, c); vertex(x, y1, u0, v1, c);
}

void Overlay::circle(float cx, float cy, float r, const Color& c, int segments) {
    (void)segments;
    if (r <= 0) return;
    roundRect(cx - r, cy - r, r * 2, r * 2, r, c);
}

void Overlay::roundRect(float x, float y, float w, float h, float radius, const Color& c, float border,
                        const Color* bottom) {
    if (w <= 0 || h <= 0) return;
    const float m = 1.5f;
    float hw = w * 0.5f, hh = h * 0.5f;
    float r = std::max(0.0f, std::min(radius, std::min(hw, hh)));
    const float s[4] = {hw, hh, r, std::max(0.0f, border)};
    const float e[4] = {1, 0, 0, 0};
    shapeQuad(x - m, y - m, x + w + m, y + h + m, c, bottom ? *bottom : c, -hw - m, -hh - m, hw + m, hh + m, s, e);
}

void Overlay::ring(float cx, float cy, float radius, float thickness, const Color& c, float start, float sweep) {
    if (radius <= 0 || thickness <= 0 || sweep <= 0) return;
    float R = radius + thickness * 0.5f + 1.5f;
    const float s[4] = {radius, thickness, start, std::min(sweep, 6.2831853f)};
    const float e[4] = {2, 0, 0, 0};
    shapeQuad(cx - R, cy - R, cx + R, cy + R, c, c, -R, -R, R, R, s, e);
}

void Overlay::line(float x0, float y0, float x1, float y1, float width, const Color& c) {
    if (width <= 0) return;
    float m = width * 0.5f + 1.5f;
    float l = std::min(x0, x1) - m, t = std::min(y0, y1) - m, r = std::max(x0, x1) + m, b = std::max(y0, y1) + m;
    const float s[4] = {x0, y0, x1, y1};
    const float e[4] = {3, width, 0, 0};
    shapeQuad(l, t, r, b, c, c, l, t, r, b, s, e);
}

void Overlay::glow(float cx, float cy, float radius, const Color& c) {
    if (radius <= 0) return;
    const float s[4] = {radius, 0, 0, 0};
    const float e[4] = {4, 0, 0, 0};
    shapeQuad(cx - radius, cy - radius, cx + radius, cy + radius, c, c, -radius, -radius, radius, radius, s, e);
}

void Overlay::triangle(float x0, float y0, float x1, float y1, float x2, float y2, const Color& c, float round) {
    // con esquinas redondeadas el triangulo crece "round": se encoge hacia su centro para compensar
    float m = round + 1.5f;
    float l = std::min({x0, x1, x2}) - m, t = std::min({y0, y1, y2}) - m;
    float r = std::max({x0, x1, x2}) + m, b = std::max({y0, y1, y2}) + m;
    const float s[4] = {x0, y0, x1, y1};
    const float e[4] = {6, x2, y2, std::max(0.0f, round)};
    shapeQuad(l, t, r, b, c, c, l, t, r, b, s, e);
}

float Overlay::textWidth(const std::string& text, float size) const {
    return PixelFont::instance().advanceWidth(text) * (size / PixelFont::kCapHeight);
}

// Espaciado de la fuente lineal: cada letra ocupa solo lo que mide su dibujo (mas un hueco fijo),
// salvo los numeros, que miden todos igual para que un reloj no "baile" al cambiar de minuto.
float Overlay::lineAdvance(uint32_t cp, float half, float spacing, float& ox) const {
    constexpr float kGap = 1.55f;
    ox = 0;
    if (cp == ' ') return 2.6f + spacing;
    auto it = strokes_.find(cp);
    if (it == strokes_.end()) it = strokes_.find('?');
    if (it == strokes_.end() || it->second.count == 0) return PixelFont::kAdvance + spacing;
    const Strokes& g = it->second;
    float ink = g.x1 - g.x0 + 2 * half;
    if (cp >= '0' && cp <= '9') {
        float cell = 4.0f + 2 * half;
        ox = (cell - ink) * 0.5f - g.x0 + half;
        return cell + kGap + spacing;
    }
    ox = -g.x0 + half;
    return ink + kGap + spacing;
}

float Overlay::textWidth(const std::string& text, float size, float spacing, float weight) const {
    float half = std::max(0.04f, weight * 0.5f), w = 0, best = 0, last = 0, ox;
    for (size_t i = 0; i < text.size();) {
        uint32_t cp = PixelFont::decodeUtf8(text, i);
        if (cp == '\n') {
            best = std::max(best, w - last);
            w = last = 0;
            continue;
        }
        float a = lineAdvance(cp, half, spacing, ox);
        w += a;
        // al final no cuenta el hueco que va detras de la ultima letra
        last = cp == ' ' ? 0 : 1.55f + spacing;
    }
    best = std::max(best, w - last);
    return std::max(0.0f, best) * (size / PixelFont::kCapHeight);
}

void Overlay::text(const std::string& text, float x, float y, float size, const Color& c, TextAlign align,
                   bool shadow) {
    const PixelFont& font = PixelFont::instance();
    float px = size / PixelFont::kCapHeight;
    float w = font.advanceWidth(text) * px;
    if (align == TextAlign::Center) x -= w * 0.5f;
    else if (align == TextAlign::Right) x -= w;
    // y = parte de arriba de las mayusculas.
    float top = y - PixelFont::kCapTop * px;
    useTexture(atlas_);
    // Un cuadro por letra, recortado del atlas.
    auto drawPass = [&](float ox, float oy, const Color& col) {
        float gx = 0, gy = 0;
        for (size_t i = 0; i < text.size();) {
            uint32_t cp = PixelFont::decodeUtf8(text, i);
            if (cp == '\n') { gx = 0; gy += (PixelFont::kRows + 1) * px; continue; }
            if (cp != ' ') {
                auto it = atlasIndex_.find(cp);
                if (it == atlasIndex_.end()) it = atlasIndex_.find('?');
                int idx = it->second;
                float u0 = float((idx % kAtlasCols) * kCellW + 1) / atlasW_;
                float v0 = float((idx / kAtlasCols) * kCellH + 1) / atlasH_;
                float u1 = u0 + float(PixelFont::kCols) / atlasW_, v1 = v0 + float(PixelFont::kRows) / atlasH_;
                float x0 = x + ox + gx, y0 = top + oy + gy;
                float x1 = x0 + PixelFont::kCols * px, y1 = y0 + PixelFont::kRows * px;
                vertex(x0, y0, u0, v0, col); vertex(x1, y0, u1, v0, col); vertex(x1, y1, u1, v1, col);
                vertex(x0, y0, u0, v0, col); vertex(x1, y1, u1, v1, col); vertex(x0, y1, u0, v1, col);
            }
            gx += PixelFont::kAdvance * px;
        }
    };
    if (shadow) drawPass(px * 0.6f, px * 0.6f, Color{0, 0, 0, c.a * 0.5f});
    drawPass(0, 0, c);
}

void Overlay::textLine(const std::string& text, float x, float y, float size, const Color& c, TextAlign align,
                       float weight, float spacing) {
    constexpr float C = PixelFont::kCols, R = PixelFont::kRows;
    float px = size / PixelFont::kCapHeight;
    float w = textWidth(text, size, spacing, weight);
    if (align == TextAlign::Center) x -= w * 0.5f;
    else if (align == TextAlign::Right) x -= w;
    float top = y - PixelFont::kCapTop * px;
    float half = std::max(0.04f, weight * 0.5f);
    float m = half + 0.75f;
    float gx = 0, gy = 0;
    for (size_t i = 0; i < text.size();) {
        uint32_t cp = PixelFont::decodeUtf8(text, i);
        if (cp == '\n') { gx = 0; gy += (PixelFont::kRows + 1) * px; continue; }
        float ox;
        float adv = lineAdvance(cp, half, spacing, ox);
        if (cp != ' ') {
            auto it = strokes_.find(cp);
            if (it == strokes_.end()) it = strokes_.find('?');
            if (it != strokes_.end() && it->second.count > 0) {
                const float s[4] = {float(it->second.start), float(it->second.count), half, 0};
                const float e[4] = {5, 0, 0, 0};
                float gl = x + gx + ox * px;
                float x0 = gl - m * px, y0 = top + gy - m * px;
                float x1 = gl + (C + m) * px, y1 = top + gy + (R + m) * px;
                shapeQuad(x0, y0, x1, y1, c, c, -m, -m, C + m, R + m, s, e);
            }
        }
        gx += adv * px;
    }
}

void Overlay::render(int width, int height) {
    if (verts_.empty()) return;
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    shader_.use();
    glUniform2f(glGetUniformLocation(shader_.id(), "uScreen"), static_cast<float>(width), static_cast<float>(height));
    glUniform1i(glGetUniformLocation(shader_.id(), "uTexture"), 0);
    glUniform1i(glGetUniformLocation(shader_.id(), "uSegs"), 1);
    // los trazos de la fuente lineal, siempre en la unidad 1
    glActiveTexture(GL_TEXTURE0 + 1);
    glBindTexture(GL_TEXTURE_2D, strokeTex_);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, verts_.size() * sizeof(float), verts_.data(), GL_STREAM_DRAW);
    for (const Batch& b : batches_) {
        glBindTexture(GL_TEXTURE_2D, b.texture);
        glDrawArrays(GL_TRIANGLES, static_cast<GLint>(b.start), static_cast<GLsizei>(b.count));
    }
    glBindVertexArray(0);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
}

}  // namespace nioro
