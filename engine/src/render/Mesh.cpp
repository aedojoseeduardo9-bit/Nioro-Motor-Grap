#include "nioro/render/Mesh.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace nioro {

namespace shapes {

MeshData cube(float size) {
    MeshData d;
    float h = size * 0.5f;
    // 6 caras, 4 vertices cada una (normales planas).
    const Vec3 normals[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (const Vec3& n : normals) {
        Vec3 u = std::fabs(n.y) > 0.5f ? Vec3(1, 0, 0) : Vec3(0, 1, 0);
        Vec3 v = cross(n, u);
        uint32_t base = static_cast<uint32_t>(d.vertices.size());
        const float sx[4] = {-1, 1, 1, -1};
        const float sy[4] = {-1, -1, 1, 1};
        for (int i = 0; i < 4; ++i) {
            Vec3 p = (n + u * sx[i] + v * sy[i]) * h;
            d.vertices.push_back({p, n, (sx[i] + 1) * 0.5f, 1.0f - (sy[i] + 1) * 0.5f});
        }
        // Orden antihorario visto desde fuera.
        Vec3 e1 = d.vertices[base + 1].position - d.vertices[base].position;
        Vec3 e2 = d.vertices[base + 2].position - d.vertices[base].position;
        if (dot(cross(e1, e2), n) > 0) {
            d.indices.insert(d.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
        } else {
            d.indices.insert(d.indices.end(), {base, base + 2, base + 1, base, base + 3, base + 2});
        }
    }
    return d;
}

MeshData plane(float size, int divisions) {
    MeshData d;
    if (divisions < 1) divisions = 1;
    float h = size * 0.5f;
    for (int z = 0; z <= divisions; ++z)
        for (int x = 0; x <= divisions; ++x) {
            float fx = -h + size * x / divisions;
            float fz = -h + size * z / divisions;
            d.vertices.push_back({{fx, 0, fz}, {0, 1, 0}, float(x) / divisions, float(z) / divisions});
        }
    uint32_t row = divisions + 1;
    for (int z = 0; z < divisions; ++z)
        for (int x = 0; x < divisions; ++x) {
            uint32_t a = z * row + x, b = a + 1, c = a + row, e = c + 1;
            d.indices.insert(d.indices.end(), {a, c, b, b, c, e});
        }
    return d;
}

MeshData sphere(float radius, int segments, int rings) {
    MeshData d;
    for (int r = 0; r <= rings; ++r) {
        float v = static_cast<float>(r) / rings;
        float phi = v * kPi;
        for (int s = 0; s <= segments; ++s) {
            float u = static_cast<float>(s) / segments;
            float theta = u * 2.0f * kPi;
            Vec3 n(std::sin(phi) * std::cos(theta), std::cos(phi), std::sin(phi) * std::sin(theta));
            d.vertices.push_back({n * radius, n, u, v});
        }
    }
    uint32_t row = segments + 1;
    for (int r = 0; r < rings; ++r)
        for (int s = 0; s < segments; ++s) {
            uint32_t a = r * row + s, b = a + 1, c = a + row, e = c + 1;
            d.indices.insert(d.indices.end(), {a, b, c, b, e, c});
        }
    return d;
}

namespace {
void addCap(MeshData& d, float radius, float y, bool up, int segments) {
    Vec3 n(0, up ? 1.0f : -1.0f, 0);
    uint32_t center = static_cast<uint32_t>(d.vertices.size());
    d.vertices.push_back({{0, y, 0}, n});
    for (int s = 0; s <= segments; ++s) {
        float t = 2.0f * kPi * s / segments;
        d.vertices.push_back({{std::cos(t) * radius, y, std::sin(t) * radius}, n});
    }
    for (int s = 0; s < segments; ++s) {
        uint32_t a = center + 1 + s, b = a + 1;
        if (up) d.indices.insert(d.indices.end(), {center, b, a});
        else d.indices.insert(d.indices.end(), {center, a, b});
    }
}
}  // namespace

MeshData cylinder(float radius, float height, int segments) {
    MeshData d;
    float h = height * 0.5f;
    for (int s = 0; s <= segments; ++s) {
        float t = 2.0f * kPi * s / segments;
        Vec3 n(std::cos(t), 0, std::sin(t));
        d.vertices.push_back({{n.x * radius, -h, n.z * radius}, n});
        d.vertices.push_back({{n.x * radius, h, n.z * radius}, n});
    }
    for (int s = 0; s < segments; ++s) {
        uint32_t a = s * 2, b = a + 1, c = a + 2, e = a + 3;
        d.indices.insert(d.indices.end(), {a, b, c, c, b, e});
    }
    addCap(d, radius, h, true, segments);
    addCap(d, radius, -h, false, segments);
    return d;
}

MeshData cone(float radius, float height, int segments) {
    MeshData d;
    float h = height * 0.5f;
    float slope = radius / height;
    for (int s = 0; s <= segments; ++s) {
        float t = 2.0f * kPi * s / segments;
        Vec3 n = normalize(Vec3(std::cos(t), slope, std::sin(t)));
        d.vertices.push_back({{std::cos(t) * radius, -h, std::sin(t) * radius}, n});
        d.vertices.push_back({{0, h, 0}, n});
    }
    for (int s = 0; s < segments; ++s) {
        uint32_t a = s * 2, b = a + 1, c = a + 2;
        d.indices.insert(d.indices.end(), {a, b, c});
    }
    addCap(d, radius, -h, false, segments);
    return d;
}

MeshData torus(float radius, float tube, int segments, int sides) {
    MeshData d;
    for (int i = 0; i <= segments; ++i) {
        float u = 2.0f * kPi * i / segments;
        Vec3 center(std::cos(u) * radius, 0, std::sin(u) * radius);
        for (int j = 0; j <= sides; ++j) {
            float v = 2.0f * kPi * j / sides;
            Vec3 n(std::cos(u) * std::cos(v), std::sin(v), std::sin(u) * std::cos(v));
            d.vertices.push_back({center + n * tube, n});
        }
    }
    uint32_t row = sides + 1;
    for (int i = 0; i < segments; ++i)
        for (int j = 0; j < sides; ++j) {
            uint32_t a = i * row + j, b = a + 1, c = a + row, e = c + 1;
            d.indices.insert(d.indices.end(), {a, b, c, b, e, c});
        }
    return d;
}

MeshData quad(float size) {
    MeshData d;
    float h = size * 0.5f;
    Vec3 n(0, 0, 1);
    d.vertices = {{{-h, -h, 0}, n, 0, 1}, {{h, -h, 0}, n, 1, 1}, {{h, h, 0}, n, 1, 0}, {{-h, h, 0}, n, 0, 0}};
    d.indices = {0, 1, 2, 0, 2, 3};
    return d;
}

MeshData disc(float radius, int segments) {
    MeshData d;
    Vec3 n(0, 0, 1);
    d.vertices.push_back({{0, 0, 0}, n, 0.5f, 0.5f});
    for (int s = 0; s <= segments; ++s) {
        float t = 2.0f * kPi * s / segments;
        d.vertices.push_back({{std::cos(t) * radius, std::sin(t) * radius, 0}, n, 0.5f + std::cos(t) * 0.5f,
                              0.5f - std::sin(t) * 0.5f});
    }
    for (int s = 0; s < segments; ++s) d.indices.insert(d.indices.end(), {0u, uint32_t(s + 1), uint32_t(s + 2)});
    return d;
}

MeshData arc(float angleDegrees, float thickness, int segments) {
    MeshData d;
    Vec3 n(0, 0, 1);
    float outer = 0.5f, inner = 0.5f * (1.0f - thickness);
    if (segments <= 0) segments = std::max(4, int(angleDegrees / 3.0f));
    float total = angleDegrees * kPi / 180.0f;
    for (int s = 0; s <= segments; ++s) {
        float t = total * s / segments;
        float c = std::cos(t), sn = std::sin(t);
        d.vertices.push_back({{c * inner, sn * inner, 0}, n});
        d.vertices.push_back({{c * outer, sn * outer, 0}, n});
    }
    for (int s = 0; s < segments; ++s) {
        uint32_t a = s * 2, b = a + 1, c = a + 2, e = a + 3;
        d.indices.insert(d.indices.end(), {a, b, e, a, e, c});
    }
    return d;
}

}  // namespace shapes

Mesh::Mesh(const MeshData& data) {
    count_ = static_cast<uint32_t>(data.indices.size());
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ibo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, data.vertices.size() * sizeof(Vertex), data.vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, data.indices.size() * sizeof(uint32_t), data.indices.data(),
                 GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, u)));
    glBindVertexArray(0);
}

Mesh::~Mesh() { release(); }

Mesh::Mesh(Mesh&& o) noexcept : vao_(o.vao_), vbo_(o.vbo_), ibo_(o.ibo_), count_(o.count_) {
    o.vao_ = o.vbo_ = o.ibo_ = 0;
    o.count_ = 0;
}

Mesh& Mesh::operator=(Mesh&& o) noexcept {
    if (this != &o) {
        release();
        vao_ = o.vao_; vbo_ = o.vbo_; ibo_ = o.ibo_; count_ = o.count_;
        o.vao_ = o.vbo_ = o.ibo_ = 0;
        o.count_ = 0;
    }
    return *this;
}

void Mesh::release() {
    if (ibo_) glDeleteBuffers(1, &ibo_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    vao_ = vbo_ = ibo_ = 0;
}

void Mesh::draw() const {
    if (!vao_) return;
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(count_), GL_UNSIGNED_INT, nullptr);
}

}  // namespace nioro
