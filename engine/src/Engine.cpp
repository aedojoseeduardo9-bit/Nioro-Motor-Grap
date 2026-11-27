#include "nioro/Engine.h"

#include <cstdio>
#include <fstream>
#include <sstream>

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
    if (!overlay_.init()) {
        NIORO_ERROR("No se pudo iniciar la interfaz 2D");
        return false;
    }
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
    overlay_.clear();
    scripts_.update(dt);
}

void Engine::render() {
    renderer_.render(scene_, materials_);
    overlay_.render(renderer_.width(), renderer_.height());
}

namespace {
std::string saveName(const std::string& gameDir) {
    std::string d = gameDir;
    while (!d.empty() && (d.back() == '/' || d.back() == '\\')) d.pop_back();
    size_t p = d.find_last_of("/\\");
    std::string name = p == std::string::npos ? d : d.substr(p + 1);
    return (name.empty() ? std::string("juego") : name) + ".json";
}
}  // namespace

std::string Engine::loadSave() const {
    if (saveDir_.empty()) return "{}";
    std::ifstream in(fs::join(saveDir_, saveName(gameDir_)), std::ios::binary);
    if (!in) return "{}";
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

bool Engine::writeSave(const std::string& json) const {
    if (saveDir_.empty()) return false;
    std::string path = fs::join(saveDir_, saveName(gameDir_));
    std::string tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        out << json;
    }
    std::remove(path.c_str());
    return std::rename(tmp.c_str(), path.c_str()) == 0;
}

bool Engine::screenshot(const std::string& pngPath) {
    auto px = renderer_.readPixels();
    bool ok = writePng(pngPath, renderer_.width(), renderer_.height(), px, true);
    if (ok) NIORO_INFO("Captura guardada: " + pngPath);
    else NIORO_ERROR("No se pudo guardar la captura: " + pngPath);
    return ok;
}

}  // namespace nioro
