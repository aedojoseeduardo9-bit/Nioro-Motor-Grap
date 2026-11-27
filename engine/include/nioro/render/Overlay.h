// Nioro Motor Grap - Capa 2D de interfaz (texto y rectangulos sobre la escena).
// Funciona en "modo inmediato": cada frame el juego vuelve a dibujar su interfaz.
// Coordenadas en pixeles, origen arriba a la izquierda.
#pragma once

#include <string>
#include <vector>

#include "nioro/render/Shader.h"

namespace nioro {

struct Color {
    float r = 1, g = 1, b = 1, a = 1;
};

enum class TextAlign { Left = 0, Center = 1, Right = 2 };

class Overlay {
public:
    bool init();
    void clear();

    void rect(float x, float y, float w, float h, const Color& c);
    // size = altura aproximada de las letras en pixeles.
    void text(const std::string& text, float x, float y, float size, const Color& c, TextAlign align);
    float textWidth(const std::string& text, float size) const;

    void render(int width, int height);

private:
    void quad(float x0, float y0, float x1, float y1, const Color& c);
    Shader shader_;
    GLuint vao_ = 0, vbo_ = 0;
    std::vector<float> verts_;  // x, y, r, g, b, a
};

}  // namespace nioro
