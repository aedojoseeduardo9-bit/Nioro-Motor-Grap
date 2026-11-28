// Nioro Motor Grap - Capa 2D de interfaz (texto, rectangulos, circulos e imagenes).
// Funciona en "modo inmediato": cada frame el juego vuelve a dibujar su interfaz.
// Coordenadas en pixeles, origen arriba a la izquierda.
//
// Ademas de imagenes y la fuente de pixeles, dibuja formas suaves calculadas por distancia
// (bordes sin dientes a cualquier tamano): tarjetas con esquinas redondeadas, anillos y arcos,
// lineas con puntas redondas, halos de luz y la fuente "lineal" (la misma fuente de pixeles,
// unida con trazos finos: sirve para los numeros grandes y finos del estilo Nioro Box).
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
    // Circulo relleno (suave; segments ya no se usa, queda por compatibilidad).
    void circle(float cx, float cy, float radius, const Color& c, int segments = 40);
    // Imagen (textura GL) en un rectangulo; u0..v1 = parte de la imagen.
    void image(GLuint texture, float x, float y, float w, float h, const Color& tint,
               float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1);
    // size = altura de las mayusculas en pixeles. shadow = sombra suave debajo.
    void text(const std::string& text, float x, float y, float size, const Color& c, TextAlign align,
              bool shadow = false);
    float textWidth(const std::string& text, float size) const;

    // ---- formas suaves
    // Rectangulo con esquinas redondeadas. border > 0 = solo el borde (grosor en pixeles).
    // bottom = color de abajo para un degradado vertical (nullptr = color liso).
    void roundRect(float x, float y, float w, float h, float radius, const Color& c, float border = 0,
                   const Color* bottom = nullptr);
    // Anillo (o arco). start y sweep en radianes, 0 = arriba, en el sentido del reloj.
    void ring(float cx, float cy, float radius, float thickness, const Color& c, float start = 0,
              float sweep = 6.2831853f);
    // Linea con puntas redondas.
    void line(float x0, float y0, float x1, float y1, float width, const Color& c);
    // Halo de luz que se desvanece hacia fuera (fondos con brillo).
    void glow(float cx, float cy, float radius, const Color& c);
    // Triangulo relleno; round = esquinas redondeadas (pixeles).
    void triangle(float x0, float y0, float x1, float y1, float x2, float y2, const Color& c, float round = 0);
    // Texto con la fuente lineal. weight = grosor del trazo (0.3 fina, 0.6 normal, 1 negrita).
    // spacing = separacion extra entre letras (en pixeles de fuente; puede ser negativa).
    void textLine(const std::string& text, float x, float y, float size, const Color& c, TextAlign align,
                  float weight, float spacing);
    // ancho del texto con la fuente lineal (proporcional; los numeros miden todos lo mismo)
    float textWidth(const std::string& text, float size, float spacing, float weight = 0.62f) const;

    void render(int width, int height);

private:
    void vertex(float x, float y, float u, float v, const Color& c);
    // vertice de una forma suave: (lx, ly) = punto en el espacio de la forma
    void shapeVertex(float x, float y, const Color& c, float lx, float ly, const float* shape, const float* extra);
    void shapeQuad(float x0, float y0, float x1, float y1, const Color& top, const Color& bottom, float lx0, float ly0,
                   float lx1, float ly1, const float* shape, const float* extra);
    void useTexture(GLuint tex);

    struct Batch { GLuint texture; size_t start, count; };
    // Atlas de la fuente: una textura con todas las letras (1 cuadro por letra).
    GLuint atlas_ = 0;
    int atlasW_ = 0, atlasH_ = 0;
    std::unordered_map<uint32_t, int> atlasIndex_;
    void buildAtlas();
    // Fuente lineal: los trazos de cada letra en una textura de datos (x0, y0, x1, y1 por texel).
    // x0..x1 = de donde a donde llegan los trazos (centros), para el espaciado proporcional
    struct Strokes { int start = 0, count = 0; float x0 = 0, x1 = 0; };
    // avance de una letra de la fuente lineal; ox = donde dibujarla respecto al cursor
    float lineAdvance(uint32_t cp, float half, float spacing, float& ox) const;
    GLuint strokeTex_ = 0;
    std::unordered_map<uint32_t, Strokes> strokes_;
    void buildStrokes();
    Shader shader_;
    GLuint vao_ = 0, vbo_ = 0, white_ = 0;
    // x, y, u, v, r, g, b, a, lx, ly, forma(4), extra(4)
    std::vector<float> verts_;
    std::vector<Batch> batches_;
};

}  // namespace nioro
