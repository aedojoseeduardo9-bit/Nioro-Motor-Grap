// Nioro Motor Grap - Estado de entrada (teclado, raton y toque).
#pragma once

#include <string>
#include <unordered_set>

namespace nioro {

struct Input {
    // Nombres de teclas: "A".."Z", "0".."9", "Space", "Enter", "Escape",
    // "ArrowLeft", "ArrowRight", "ArrowUp", "ArrowDown", "Shift", "Ctrl".
    std::unordered_set<std::string> keysDown;
    float pointerX = 0, pointerY = 0;  // en pixeles, origen arriba-izquierda
    bool pointerDown = false;          // boton izquierdo o dedo en pantalla

    bool key(const std::string& name) const { return keysDown.count(name) > 0; }
};

}  // namespace nioro
