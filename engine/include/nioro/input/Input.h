// Nioro Motor Grap - Estado de entrada (teclado, raton y toque).
#pragma once

#include <string>
#include <unordered_set>
#include <vector>

namespace nioro {

struct Input {
    // Nombres de teclas: "A".."Z", "0".."9", "Space", "Enter", "Escape",
    // "ArrowLeft", "ArrowRight", "ArrowUp", "ArrowDown", "Shift", "Ctrl".
    std::unordered_set<std::string> keysDown;
    float pointerX = 0, pointerY = 0;  // en pixeles, origen arriba-izquierda
    bool pointerDown = false;          // boton izquierdo o dedo en pantalla

    // Todos los dedos en pantalla (en PC, el raton cuenta como el dedo 0).
    struct Touch { int id; float x, y; };
    std::vector<Touch> touches;

    // Para editores y campos de texto (se vacian cada frame):
    std::string typed;                    // texto escrito en este frame (UTF-8)
    std::vector<std::string> keyEvents;   // teclas pulsadas, con auto-repeticion
    float wheel = 0;                      // rueda del raton (+ arriba)

    void endFrame() {
        typed.clear();
        keyEvents.clear();
        wheel = 0;
    }

    bool key(const std::string& name) const { return keysDown.count(name) > 0; }
};

}  // namespace nioro
