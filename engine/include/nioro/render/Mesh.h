// Nioro Motor Grap - Mallas en GPU y generadores de formas basicas.
#pragma once

#include <cstdint>
#include <vector>

#include "nioro/core/Math.h"
#include "nioro/render/GL.h"

namespace nioro {

struct Vertex {
    Vec3 position;
    Vec3 normal;
    float u = 0, v = 0;  // coordenadas de textura
};

struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

// Formas incluidas en el motor.
namespace shapes {
MeshData cube(float size = 1.0f);
MeshData plane(float size = 1.0f, int divisions = 1);
MeshData sphere(float radius = 0.5f, int segments = 48, int rings = 24);
MeshData cylinder(float radius = 0.5f, float height = 1.0f, int segments = 48);
MeshData cone(float radius = 0.5f, float height = 1.0f, int segments = 48);
MeshData torus(float radius = 0.5f, float tube = 0.18f, int segments = 64, int sides = 24);
// Formas planas en el plano XY (miran hacia +Z), para juegos 2D.
MeshData quad(float size = 1.0f);
MeshData disc(float radius = 0.5f, int segments = 64);
// Sector de anillo plano: de 0 a angleDegrees, radio exterior 0.5.
MeshData arc(float angleDegrees = 90.0f, float thickness = 0.18f, int segments = 0);
}  // namespace shapes

class Mesh {
public:
    Mesh() = default;
    explicit Mesh(const MeshData& data);
    ~Mesh();
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& o) noexcept;
    Mesh& operator=(Mesh&& o) noexcept;

    void draw() const;
    uint32_t indexCount() const { return count_; }

private:
    void release();
    GLuint vao_ = 0, vbo_ = 0, ibo_ = 0;
    uint32_t count_ = 0;
};

}  // namespace nioro
