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
#include "nioro/render/Texture.h"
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

    // Texturas: devuelve un id (>= 0) o -1 si falla.
    int addTexture(const Image& img, bool pixelArt);
    const Texture* texture(int id) const;
    GLuint whiteTexture() const { return white_ ? white_->id() : 0; }

    // Datos de la camara del ultimo frame (para particulas).
    const Mat4& viewProj() const { return viewProj_; }
    Vec3 cameraRight() const { return camRight_; }
    Vec3 cameraUp() const { return camUp_; }

    // Lee el framebuffer actual en RGBA8 (filas de abajo hacia arriba).
    std::vector<uint8_t> readPixels() const;

    int width() const { return width_; }
    int height() const { return height_; }
    const RenderStats& stats() const { return stats_; }
    const char* backendName() const { return "OpenGL ES 3.0"; }

private:
    const Material& material(const MaterialLibrary& lib, uint32_t id);
    const Mesh* meshFor(const Entity& e);
    void drawEntity(const Entity& e, const MaterialLibrary& materials);

    Shader pbr_;
    Shader sky_;
    GLuint skyVao_ = 0;
    std::array<std::unique_ptr<Mesh>, static_cast<size_t>(MeshType::Count)> meshes_;
    std::unordered_map<uint32_t, Material> materialCache_;
    std::unordered_map<int, std::unique_ptr<Mesh>> arcMeshes_;  // por grados
    std::vector<std::unique_ptr<Texture>> textures_;
    std::unique_ptr<Texture> white_;
    Mat4 viewProj_ = Mat4::identity();
    Vec3 camRight_{1, 0, 0}, camUp_{0, 1, 0};
    int width_ = 1, height_ = 1;
    RenderStats stats_;
};

}  // namespace nioro
