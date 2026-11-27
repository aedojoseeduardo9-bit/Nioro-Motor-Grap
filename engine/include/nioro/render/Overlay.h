// Nioro Motor Grap - Capa 2D de interfaz (texto, rectangulos, circulos e imagenes).
// Funciona en "modo inmediato": cada frame el juego vuelve a dibujar su interfaz.
// Coordenadas en pixeles, origen arriba a la izquierda.
#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "nioro/render/Shader.h"

namespace nioro {

struct Color {
    float r = 1, g = 1, b = 1, a = 1;
};

enum class TextAlign { Left = 0, Center = 1, Right = 2 };

class Overlay {
public:
    bool init(GLuint whiteTexture);
    void clear();

    void rect(float x, float y, float w, float h, const Color& c);
    void circle(float cx, float cy, float radius, const Color& c, int segments = 40);
    // Imagen (textura GL) en un rectangulo; u0..v1 = parte de la imagen.
    void image(GLuint texture, float x, float y, float w, float h, const Color& tint,
               float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1);
    // size = altura de las mayusculas en pixeles. shadow = sombra suave debajo.
    void text(const std::string& text, float x, float y, float size, const Color& c, TextAlign align,
              bool shadow = false);
    float textWidth(const std::string& text, float size) const;

    void render(int width, int height);

private:
    void vertex(float x, float y, float u, float v, const Color& c);
    void useTexture(GLuint tex);

    struct Batch { GLuint texture; size_t start, count; };
    // Atlas de la fuente: una textura con todas las letras (1 cuadro por letra).
    GLuint atlas_ = 0;
    int atlasW_ = 0, atlasH_ = 0;
    std::unordered_map<uint32_t, int> atlasIndex_;
    void buildAtlas();
    Shader shader_;
    GLuint vao_ = 0, vbo_ = 0, white_ = 0;
    std::vector<float> verts_;  // x, y, u, v, r, g, b, a
    std::vector<Batch> batches_;
};

}  // namespace nioro
