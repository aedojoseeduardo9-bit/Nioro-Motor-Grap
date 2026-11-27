#include "nioro/render/Overlay.h"

#include <cstring>

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#include "../../third_party/stb_easy_font.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace nioro {

namespace {
const char* kVs = R"(#version 300 es
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec4 aColor;
uniform vec2 uScreen;
out vec4 vColor;
void main() {
    vColor = aColor;
    vec2 ndc = vec2(aPos.x / uScreen.x * 2.0 - 1.0, 1.0 - aPos.y / uScreen.y * 2.0);
    gl_Position = vec4(ndc, 0.0, 1.0);
}
)";
const char* kFs = R"(#version 300 es
precision mediump float;
in vec4 vColor;
out vec4 fragColor;
void main() { fragColor = vColor; }
)";

constexpr float kFontHeight = 7.0f;  // altura de las mayusculas en stb_easy_font

// stb_easy_font solo entiende ASCII: cambia letras con tilde por su base.
std::string toAscii(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) { out += static_cast<char>(c); continue; }
        if (c == 0xC3 && i + 1 < s.size()) {
            unsigned char d = static_cast<unsigned char>(s[++i]);
            const char* map = nullptr;
            switch (d) {
                case 0xA1: map = "a"; break; case 0x81: map = "A"; break;
                case 0xA9: map = "e"; break; case 0x89: map = "E"; break;
                case 0xAD: map = "i"; break; case 0x8D: map = "I"; break;
                case 0xB3: map = "o"; break; case 0x93: map = "O"; break;
                case 0xBA: case 0xBC: map = "u"; break; case 0x9A: case 0x9C: map = "U"; break;
                case 0xB1: map = "n"; break; case 0x91: map = "N"; break;
                default: map = "?"; break;
            }
            out += map;
            continue;
        }
        if (c == 0xC2 && i + 1 < s.size()) {  // ¡ ¿
            ++i;
            continue;
        }
        // Otros caracteres multibyte: se omiten.
        while (i + 1 < s.size() && (static_cast<unsigned char>(s[i + 1]) & 0xC0) == 0x80) ++i;
    }
    return out;
}
}  // namespace

bool Overlay::init() {
    if (!shader_.compile(kVs, kFs)) return false;
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof(float), reinterpret_cast<void*>(2 * sizeof(float)));
    glBindVertexArray(0);
    return true;
}

void Overlay::clear() { verts_.clear(); }

void Overlay::quad(float x0, float y0, float x1, float y1, const Color& c) {
    const float v[6][2] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y0}, {x1, y1}, {x0, y1}};
    for (const auto& p : v) verts_.insert(verts_.end(), {p[0], p[1], c.r, c.g, c.b, c.a});
}

void Overlay::rect(float x, float y, float w, float h, const Color& c) { quad(x, y, x + w, y + h, c); }

float Overlay::textWidth(const std::string& text, float size) const {
    std::string a = toAscii(text);
    return stb_easy_font_width(a.data()) * (size / kFontHeight);
}

void Overlay::text(const std::string& text, float x, float y, float size, const Color& c, TextAlign align) {
    std::string a = toAscii(text);
    if (a.empty()) return;
    float scale = size / kFontHeight;
    float w = stb_easy_font_width(a.data()) * scale;
    if (align == TextAlign::Center) x -= w * 0.5f;
    else if (align == TextAlign::Right) x -= w;

    static std::vector<char> buffer(1 << 16);
    size_t needed = a.size() * 270 * 4;  // de sobra
    if (buffer.size() < needed) buffer.resize(needed);
    unsigned char col[4] = {255, 255, 255, 255};
    int quads = stb_easy_font_print(0, 0, a.data(), col, buffer.data(), static_cast<int>(buffer.size()));
    // Cada vertice: x, y, z (float) + color (4 bytes) = 16 bytes; 4 vertices por quad.
    for (int q = 0; q < quads; ++q) {
        const float* v0 = reinterpret_cast<const float*>(buffer.data() + (q * 4 + 0) * 16);
        const float* v2 = reinterpret_cast<const float*>(buffer.data() + (q * 4 + 2) * 16);
        quad(x + v0[0] * scale, y + v0[1] * scale, x + v2[0] * scale, y + v2[1] * scale, c);
    }
}

void Overlay::render(int width, int height) {
    if (verts_.empty()) return;
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    shader_.use();
    glUniform2f(glGetUniformLocation(shader_.id(), "uScreen"), static_cast<float>(width), static_cast<float>(height));
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, verts_.size() * sizeof(float), verts_.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts_.size() / 6));
    glBindVertexArray(0);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
}

}  // namespace nioro
