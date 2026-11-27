// Nioro Motor Grap - Renderizador PBR (OpenGL ES 3.0).
#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "nioro/material/Material.h"
#include "nioro/render/Mesh.h"
#include "nioro/render/Shader.h"
#include "nioro/scene/Scene.h"

namespace nioro {

class MaterialLibrary;

struct RenderStats {
    uint32_t drawCalls = 0;
    uint32_t triangles = 0;
};

class Renderer {
public:
    bool init();
    void resize(int width, int height);
    void render(const Scene& scene, const MaterialLibrary& materials);

    // Lee el framebuffer actual en RGBA8 (filas de abajo hacia arriba).
    std::vector<uint8_t> readPixels() const;

    int width() const { return width_; }
    int height() const { return height_; }
    const RenderStats& stats() const { return stats_; }
    const char* backendName() const { return "OpenGL ES 3.0"; }

private:
    const Material& material(const MaterialLibrary& lib, uint32_t id);
    const Mesh* meshFor(const Entity& e);

    Shader pbr_;
    Shader sky_;
    GLuint skyVao_ = 0;
    std::array<std::unique_ptr<Mesh>, static_cast<size_t>(MeshType::Count)> meshes_;
    std::unordered_map<uint32_t, Material> materialCache_;
    std::unordered_map<int, std::unique_ptr<Mesh>> arcMeshes_;  // por grados
    int width_ = 1, height_ = 1;
    RenderStats stats_;
};

}  // namespace nioro
