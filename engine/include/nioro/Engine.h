// Nioro Motor Grap - Clase principal del motor.
//
// Uso tipico desde una plataforma (PC o Android):
//   nioro::Engine engine;
//   engine.init(ancho, alto);           // con el contexto GL ya creado
//   engine.loadGame("ruta/al/juego");   // ejecuta main.js
//   while (corriendo) { engine.update(dt); engine.render(); swap(); }
#pragma once

#include <memory>
#include <string>

#include "nioro/input/Input.h"
#include "nioro/material/MaterialLibrary.h"
#include "nioro/render/Renderer.h"
#include "nioro/scene/Scene.h"
#include "nioro/script/ScriptEngine.h"

namespace nioro {

constexpr const char* kEngineName = "Nioro Motor Grap";
constexpr const char* kEngineVersion = "0.1.0";

class Engine {
public:
    Engine();
    ~Engine();

    bool init(int width, int height);
    void shutdown();

    // Carga un juego: una carpeta con main.js (y sus recursos).
    bool loadGame(const std::string& gameDir);
    // Carga un juego directamente desde codigo fuente (para pruebas).
    bool loadGameSource(const std::string& source, const std::string& name = "main.js");

    void resize(int width, int height);
    void update(double dt);
    void render();

    bool screenshot(const std::string& pngPath);

    Scene& scene() { return scene_; }
    Input& input() { return input_; }
    Renderer& renderer() { return renderer_; }
    const MaterialLibrary& materials() const { return materials_; }
    const std::string& gameDir() const { return gameDir_; }
    double time() const { return time_; }
    int width() const { return renderer_.width(); }
    int height() const { return renderer_.height(); }

    void requestQuit() { quit_ = true; }
    bool quitRequested() const { return quit_; }

private:
    Scene scene_;
    Input input_;
    Renderer renderer_;
    MaterialLibrary materials_;
    ScriptEngine scripts_;
    std::string gameDir_;
    double time_ = 0;
    bool started_ = false;
    bool quit_ = false;
};

}  // namespace nioro
