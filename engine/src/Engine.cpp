#include "nioro/Engine.h"

#include "nioro/core/FileSystem.h"
#include "nioro/core/Log.h"
#include "nioro/render/Image.h"

namespace nioro {

Engine::Engine() = default;
Engine::~Engine() { shutdown(); }

bool Engine::init(int width, int height) {
    NIORO_INFO(std::string(kEngineName) + " v" + kEngineVersion);
    if (!renderer_.init()) {
        NIORO_ERROR("No se pudo iniciar el renderizador");
        return false;
    }
    renderer_.resize(width, height);
    if (!scripts_.init(*this)) {
        NIORO_ERROR("No se pudo iniciar JavaScript");
        return false;
    }
    NIORO_INFO("Materiales disponibles: " + std::to_string(materials_.count()));
    return true;
}

void Engine::shutdown() { scripts_.shutdown(); }

bool Engine::loadGame(const std::string& gameDir) {
    gameDir_ = gameDir;
    std::string path = fs::join(gameDir, "main.js");
    auto src = fs::readFile(path);
    if (!src) {
        NIORO_ERROR("No se encontro " + path);
        return false;
    }
    return loadGameSource(*src, path);
}

bool Engine::loadGameSource(const std::string& source, const std::string& name) {
    started_ = false;
    bool ok = scripts_.run(source, name);
    if (ok) NIORO_INFO("Juego cargado: " + name + " (" + std::to_string(scene_.aliveCount()) + " entidades)");
    return ok;
}

void Engine::resize(int width, int height) { renderer_.resize(width, height); }

void Engine::update(double dt) {
    if (!started_) {
        started_ = true;
        scripts_.start();
    }
    time_ += dt;
    scripts_.update(dt);
}

void Engine::render() { renderer_.render(scene_, materials_); }

bool Engine::screenshot(const std::string& pngPath) {
    auto px = renderer_.readPixels();
    bool ok = writePng(pngPath, renderer_.width(), renderer_.height(), px, true);
    if (ok) NIORO_INFO("Captura guardada: " + pngPath);
    else NIORO_ERROR("No se pudo guardar la captura: " + pngPath);
    return ok;
}

}  // namespace nioro
