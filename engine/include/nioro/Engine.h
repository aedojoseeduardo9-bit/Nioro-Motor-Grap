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

#include <unordered_map>

#include "nioro/audio/Audio.h"
#include "nioro/input/Input.h"
#include "nioro/physics/Physics.h"
#include "nioro/render/Particles.h"
#include "nioro/material/MaterialLibrary.h"
#include "nioro/render/Overlay.h"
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
    Overlay& overlay() { return overlay_; }
    AudioEngine& audio() { return audio_; }
    ParticleSystem& particles() { return particles_; }
    PhysicsWorld& physics() { return physics_; }

    // Recursos del juego (rutas relativas a la carpeta del juego). Se cachean.
    int loadImage(const std::string& name, bool pixelArt = true);  // id de textura o -1
    // Registra una imagen creada en codigo con ese nombre (reemplaza si existe).
    int addImage(const std::string& name, const Image& img, bool pixelArt = true);
    int loadSound(const std::string& name);                         // id de sonido o -1
    int presetSound(const std::string& preset);                     // efecto sintetizado o -1

    // Carpeta donde se guardan las partidas (storage.set/get en JS).
    void setSaveDir(const std::string& dir) { saveDir_ = dir; }
    std::string loadSave() const;
    bool writeSave(const std::string& json) const;
    const MaterialLibrary& materials() const { return materials_; }
    const std::string& gameDir() const { return gameDir_; }
    double time() const { return time_; }
    int width() const { return renderer_.width(); }
    int height() const { return renderer_.height(); }

    // Cambiar de juego dentro de la misma app (ruta relativa a la carpeta inicial).
    // Se aplica al empezar el siguiente frame.
    void requestGame(const std::string& relativePath) { pendingGame_ = relativePath; hasPending_ = true; }
    // Volver al juego inicial (por ejemplo, el menu). false si ya estamos en el.
    bool goBack();
    bool canGoBack() const { return !rootDir_.empty() && gameDir_ != rootDir_; }
    const std::string& rootDir() const { return rootDir_; }

    void requestQuit() { quit_ = true; }
    bool quitRequested() const { return quit_; }

private:
    Scene scene_;
    Input input_;
    Renderer renderer_;
    Overlay overlay_;
    AudioEngine audio_;
    ParticleSystem particles_;
    PhysicsWorld physics_;
    std::unordered_map<std::string, int> imageCache_, soundCache_;
    std::string saveDir_;
    MaterialLibrary materials_;
    ScriptEngine scripts_;
    void switchGame(const std::string& dir);
    std::string gameDir_, rootDir_, pendingGame_;
    bool hasPending_ = false;
    double time_ = 0;
    bool started_ = false;
    bool quit_ = false;
};

}  // namespace nioro
