// Nioro Motor Grap - Fisica propia: gravedad, velocidad, rebotes, friccion,
// colisiones esfera/caja, deteccion de suelo y zonas "trigger".
// Las cajas no giran (AABB): ideal para plataformas, arcade y puzzles.
#pragma once

#include <utility>
#include <vector>

#include "nioro/core/Math.h"

namespace nioro {

class Scene;

enum class BodyShape : int { Auto = 0, Sphere = 1, Box = 2 };

struct BodyDesc {
    BodyShape shape = BodyShape::Auto;
    float mass = 1.0f;        // 0 = estatico (no se mueve)
    float bounce = 0.0f;      // 0..1
    float friction = 0.4f;    // 0..1
    bool trigger = false;     // detecta contactos pero no choca
    bool kinematic = false;   // lo mueve el codigo, empuja a los demas
    float gravityScale = 1.0f;
    Vec3 size{0, 0, 0};       // 0 = calcular desde la escala de la entidad
    Vec3 offset{0, 0, 0};
    bool lockZ = false;       // juegos 2D: no se mueve en Z
};

struct Body {
    bool alive = false;
    int entity = -1;
    BodyDesc desc;
    Vec3 velocity{0, 0, 0};
    bool onGround = false;
    Vec3 groundNormal{0, 1, 0};
};

class PhysicsWorld {
public:
    int add(int entity, const BodyDesc& desc);  // devuelve id de cuerpo
    void remove(int body);
    void removeEntity(int entity);
    void clear();
    Body* body(int id);
    int bodyOfEntity(int entity) const;

    void step(float dt, Scene& scene);

    Vec3 gravity{0, -9.8f, 0};
    // Pares de entidades que se tocaron en el ultimo paso.
    const std::vector<std::pair<int, int>>& contacts() const { return contacts_; }

    // Rayo: devuelve la entidad tocada (o -1) y la distancia.
    int raycast(const Scene& scene, const Vec3& origin, const Vec3& dir, float maxDist, float& hitDist) const;

private:
    struct Shape {
        bool sphere;
        Vec3 center;
        Vec3 half;     // caja
        float radius;  // esfera
    };
    Shape shapeOf(const Body& b, const Scene& scene) const;
    void solve(int ai, int bi, Scene& scene, float dt);

    std::vector<Body> bodies_;
    std::vector<std::pair<int, int>> contacts_;
};

}  // namespace nioro
