// Nioro Motor Grap - Escena: entidades, camara, luz y ambiente.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "nioro/core/Math.h"

namespace nioro {

enum class MeshType : int { Cube = 0, Sphere, Plane, Cylinder, Cone, Torus, Ring, Quad, Disc, Arc, Count };

// "cube", "sphere", "plane", "cylinder", "cone", "torus", "ring" (tambien en
// espanol: "cubo", "esfera", "plano", "cilindro", "cono", "toro", "aro").
// Formas planas 2D: "quad"/"cuadro", "disc"/"disco", "arc"/"arco".
bool meshTypeFromName(const std::string& name, MeshType& out);

struct Entity {
    bool alive = false;
    bool visible = true;
    MeshType mesh = MeshType::Cube;
    Vec3 position{0, 0, 0};
    Vec3 rotation{0, 0, 0};  // radianes (Euler X, Y, Z)
    Vec3 scale{1, 1, 1};
    uint32_t material = 0;
    Vec3 tint{1, 1, 1};  // multiplica el color del material
    float arcDegrees = 90.0f;  // solo para MeshType::Arc
    bool unlit = false;        // colores puros sin luz (ideal para 2D)
    int texture = -1;          // imagen (id de Renderer::loadTexture) o -1
    float alpha = 1.0f;        // opacidad 0..1
    float uvRect[4] = {0, 0, 1, 1};  // parte de la imagen: x, y, ancho, alto (0..1)
};

struct Camera {
    Vec3 position{0, 2, 6};
    Vec3 target{0, 0, 0};
    float fovDegrees = 60.0f;
    bool orthographic = false;   // camara 2D
    float orthoHeight = 10.0f;   // unidades visibles en vertical (modo 2D)
    float zNear = 0.1f, zFar = 500.0f;
};

struct Light {
    Vec3 direction{-0.4f, -1.0f, -0.35f};  // hacia donde apunta la luz (sol)
    Vec3 color{1.0f, 0.96f, 0.9f};
    float intensity = 3.0f;
};

struct Environment {
    Vec3 skyTop{0.18f, 0.36f, 0.75f};
    Vec3 skyHorizon{0.70f, 0.80f, 0.92f};
    Vec3 ground{0.25f, 0.23f, 0.21f};
    float ambient = 0.7f;
    float fogDensity = 0.0f;
    float exposure = 1.0f;
    bool solidBackground = false;          // fondo de un solo color (2D)
    Vec3 background{0.08f, 0.07f, 0.12f};  // sRGB
};

class Scene {
public:
    int create(MeshType mesh);
    Entity* get(int id);
    const Entity* get(int id) const;
    void destroy(int id);
    void clear();

    const std::vector<Entity>& entities() const { return entities_; }
    size_t aliveCount() const;

    Camera camera;
    Light light;
    Environment environment;

private:
    std::vector<Entity> entities_;
    std::vector<int> free_;
};

}  // namespace nioro
