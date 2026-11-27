#include "nioro/render/Overlay.h"

#include <cmath>

#include "nioro/render/Font.h"

namespace nioro {

namespace {
const char* kVs = R"(#version 300 es
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec4 aColor;
uniform vec2 uScreen;
out vec2 vUV;
out vec4 vColor;
void main() {
    vUV = aUV;
    vColor = aColor;
    vec2 ndc = vec2(aPos.x / uScreen.x * 2.0 - 1.0, 1.0 - aPos.y / uScreen.y * 2.0);
    gl_Position = vec4(ndc, 0.0, 1.0);
}
)";
const char* kFs = R"(#version 300 es
precision mediump float;
in vec2 vUV;
in vec4 vColor;
uniform sampler2D uTexture;
out vec4 fragColor;
void main() { fragColor = texture(uTexture, vUV) * vColor; }
)";
constexpr int kFloats = 8;
}  // namespace

bool Overlay::init(GLuint whiteTexture) {
    white_ = whiteTexture;
    if (!shader_.compile(kVs, kFs)) return false;
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, kFloats * sizeof(float), nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, kFloats * sizeof(float), reinterpret_cast<void*>(2 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, kFloats * sizeof(float), reinterpret_cast<void*>(4 * sizeof(float)));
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
    verts_.insert(verts_.end(), {x, y, u, v, c.r, c.g, c.b, c.a});
    batches_.back().count++;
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
    useTexture(white_);
    for (int i = 0; i < segments; ++i) {
        float a0 = 6.2831853f * i / segments, a1 = 6.2831853f * (i + 1) / segments;
        vertex(cx, cy, 0, 0, c);
        vertex(cx + std::cos(a0) * r, cy + std::sin(a0) * r, 0, 0, c);
        vertex(cx + std::cos(a1) * r, cy + std::sin(a1) * r, 0, 0, c);
    }
}

float Overlay::textWidth(const std::string& text, float size) const {
    return PixelFont::instance().advanceWidth(text) * (size / PixelFont::kCapHeight);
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
    useTexture(white_);
    auto drawPass = [&](float ox, float oy, const Color& col) {
        font.forEachPixel(text, [&](int cx, int cy) {
            float x0 = x + ox + cx * px, y0 = top + oy + cy * px;
            float x1 = x0 + px, y1 = y0 + px;
            vertex(x0, y0, 0, 0, col); vertex(x1, y0, 0, 0, col); vertex(x1, y1, 0, 0, col);
            vertex(x0, y0, 0, 0, col); vertex(x1, y1, 0, 0, col); vertex(x0, y1, 0, 0, col);
        });
    };
    if (shadow) drawPass(px * 0.6f, px * 0.6f, Color{0, 0, 0, c.a * 0.5f});
    drawPass(0, 0, c);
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
