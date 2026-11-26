// Nioro Motor Grap - Material PBR procedural.
// Todos los materiales se calculan en la GPU a partir de estos parametros:
// no hace falta ninguna textura, por eso la biblioteca ocupa casi nada.
#pragma once

#include <string>

#include "nioro/core/Math.h"

namespace nioro {

// Patrones procedurales que entiende el shader (ver shaders en Renderer.cpp).
enum class Pattern : int {
    Solid = 0,      // color liso
    Noise = 1,      // piedra, tierra, hormigon
    Wood = 2,       // anillos de madera
    Marble = 3,     // vetas de marmol
    Bricks = 4,     // ladrillos
    Tiles = 5,      // baldosas / tablero
    Fabric = 6,     // tejido
    Brushed = 7,    // metal cepillado
    Rust = 8,       // oxido / manchas
    Twill = 9,      // sarga (fibra de carbono)
};

struct Material {
    std::string name;
    Vec3 baseColor{0.8f, 0.8f, 0.8f};   // color principal (lineal)
    Vec3 secondColor{0.4f, 0.4f, 0.4f}; // color secundario del patron
    Vec3 emissive{0, 0, 0};             // luz propia
    float metallic = 0.0f;              // 0 = dielectrico, 1 = metal
    float roughness = 0.5f;             // 0 = espejo, 1 = muy rugoso
    float patternScale = 1.0f;          // tamano del patron
    float wear = 0.0f;                  // desgaste / suciedad (0..1)
    Pattern pattern = Pattern::Solid;
};

}  // namespace nioro
