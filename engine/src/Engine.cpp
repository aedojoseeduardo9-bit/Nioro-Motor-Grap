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
    if (!particles_.init()) {
        NIORO_ERROR("No se pudo iniciar las particulas");
        return false;
    }
    if (audio_.init()) NIORO_INFO("Audio listo (44100 Hz, estereo)");
    if (!overlay_.init(renderer_.whiteTexture())) {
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

void Engine::shutdown() {
    scripts_.shutdown();
    audio_.shutdown();
}

int Engine::loadImage(const std::string& name, bool pixelArt) {
    std::string key = name + (pixelArt ? "#p" : "#s");
    auto it = imageCache_.find(key);
    if (it != imageCache_.end()) return it->second;
    int id = -1;
    auto data = fs::readFile(fs::join(gameDir_, name));
    if (!data) {
        NIORO_ERROR("Imagen no encontrada: " + name);
    } else {
        Image img;
        std::string err;
        if (decodePng(reinterpret_cast<const uint8_t*>(data->data()), data->size(), img, &err))
            id = renderer_.addTexture(img, pixelArt);
        else
            NIORO_ERROR("Imagen " + name + ": " + err);
    }
    imageCache_[key] = id;
    return id;
}

int Engine::addImage(const std::string& name, const Image& img, bool pixelArt) {
    int id = renderer_.addTexture(img, pixelArt);
    imageCache_[name + (pixelArt ? "#p" : "#s")] = id;
    imageCache_[name + (pixelArt ? "#s" : "#p")] = id;
    return id;
}

int Engine::loadSound(const std::string& name) {
    auto it = soundCache_.find(name);
    if (it != soundCache_.end()) return it->second;
    int id = -1;
    auto data = fs::readFile(fs::join(gameDir_, name));
    if (!data) {
        NIORO_ERROR("Sonido no encontrado: " + name);
    } else {
        std::vector<float> s;
        std::string err;
        if (decodeWav(reinterpret_cast<const uint8_t*>(data->data()), data->size(), s, &err))
            id = audio_.addSound(std::move(s));
        else
            NIORO_ERROR("Sonido " + name + ": " + err);
    }
    soundCache_[name] = id;
    return id;
}

int Engine::presetSound(const std::string& preset) {
    std::string key = "#preset:" + preset;
    auto it = soundCache_.find(key);
    if (it != soundCache_.end()) return it->second;
    SfxParams p;
    int id = sfxPreset(preset, p) ? audio_.addSound(synthesize(p)) : -1;
    if (id < 0) NIORO_WARN("Efecto de sonido desconocido: " + preset);
    soundCache_[key] = id;
    return id;
}

bool Engine::loadGame(const std::string& gameDir) {
    if (rootDir_.empty()) rootDir_ = gameDir;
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

bool Engine::goBack() {
    if (!canGoBack()) return false;
    hasPending_ = true;
    pendingGame_.clear();
    return true;
}

void Engine::switchGame(const std::string& dir) {
    NIORO_INFO("Cambiando a: " + dir);
    audio_.stopAll();
    particles_.clear();
    physics_.clear();
    scene_ = Scene();
    overlay_.clear();
    imageCache_.clear();
    soundCache_.clear();
    input_.keysDown.clear();
    scripts_.shutdown();
    scripts_.init(*this);
    time_ = 0;
    started_ = false;
    loadGame(dir);
}

void Engine::update(double dt) {
    if (hasPending_) {
        hasPending_ = false;
        switchGame(pendingGame_.empty() ? rootDir_ : fs::join(rootDir_, pendingGame_));
    }
    if (!started_) {
        started_ = true;
        scripts_.start();
    }
    time_ += dt;
    overlay_.clear();
    physics_.step(static_cast<float>(dt), scene_);
    scripts_.update(dt);
    particles_.update(static_cast<float>(dt), scene_);
}

void Engine::render() {
    renderer_.render(scene_, materials_);
    particles_.render(renderer_.viewProj(), renderer_.cameraRight(), renderer_.cameraUp());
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
