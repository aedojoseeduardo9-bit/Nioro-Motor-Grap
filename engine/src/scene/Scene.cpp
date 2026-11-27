#include "nioro/scene/Scene.h"

#include <algorithm>
#include <cctype>

namespace nioro {

bool meshTypeFromName(const std::string& raw, MeshType& out) {
    std::string n = raw;
    std::transform(n.begin(), n.end(), n.begin(), [](unsigned char c) { return std::tolower(c); });
    struct { const char* a; const char* b; MeshType t; } table[] = {
        {"cube", "cubo", MeshType::Cube},         {"sphere", "esfera", MeshType::Sphere},
        {"plane", "plano", MeshType::Plane},      {"cylinder", "cilindro", MeshType::Cylinder},
        {"cone", "cono", MeshType::Cone},         {"torus", "toro", MeshType::Torus},
        {"ring", "aro", MeshType::Ring},          {"quad", "cuadro", MeshType::Quad},
        {"disc", "disco", MeshType::Disc},        {"arc", "arco", MeshType::Arc},
    };
    for (const auto& e : table)
        if (n == e.a || n == e.b) { out = e.t; return true; }
    return false;
}

int Scene::create(MeshType mesh) {
    int id;
    if (!free_.empty()) {
        id = free_.back();
        free_.pop_back();
        entities_[id] = Entity{};
    } else {
        id = static_cast<int>(entities_.size());
        entities_.emplace_back();
    }
    entities_[id].alive = true;
    entities_[id].mesh = mesh;
    return id;
}

Entity* Scene::get(int id) {
    if (id < 0 || id >= static_cast<int>(entities_.size()) || !entities_[id].alive) return nullptr;
    return &entities_[id];
}

const Entity* Scene::get(int id) const {
    if (id < 0 || id >= static_cast<int>(entities_.size()) || !entities_[id].alive) return nullptr;
    return &entities_[id];
}

void Scene::destroy(int id) {
    if (Entity* e = get(id)) {
        e->alive = false;
        free_.push_back(id);
    }
}

void Scene::clear() {
    entities_.clear();
    free_.clear();
}

size_t Scene::aliveCount() const {
    return static_cast<size_t>(std::count_if(entities_.begin(), entities_.end(), [](const Entity& e) { return e.alive; }));
}

}  // namespace nioro
