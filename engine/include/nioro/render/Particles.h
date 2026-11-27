// Nioro Motor Grap - Sistema de particulas (explosiones, estelas, chispas, humo...).
#pragma once

#include <cstdint>
#include <random>
#include <vector>

#include "nioro/core/Math.h"
#include "nioro/render/Shader.h"

namespace nioro {

class Scene;

enum class ParticleShape : int { Soft = 0, Circle = 1, Square = 2, Star = 3, Heart = 4, Ring = 5 };

struct ParticleDesc {
    Vec3 color{1, 1, 1};
    Vec3 colorEnd{1, 1, 1};
    float alpha = 1, alphaEnd = 0;
    float size = 0.15f, sizeEnd = 0.0f;
    float life = 0.8f, lifeRandom = 0.3f;  // segundos (+- aleatorio)
    float speed = 3.0f, speedRandom = 0.5f;
    Vec3 direction{0, 1, 0};
    float spread = 1.0f;     // 0 = solo en direction, 1 = en todas direcciones
    Vec3 gravity{0, 0, 0};
    float drag = 0.0f;       // frenado por segundo
    float spin = 0.0f;       // giro (radianes / segundo)
    bool additive = true;    // brillo que se suma (fuego, neon) o normal (humo)
    bool flat2D = false;     // dispersion solo en el plano XY
    ParticleShape shape = ParticleShape::Soft;
    Vec3 area{0, 0, 0};      // tamano de la zona de salida
};

class ParticleSystem {
public:
    bool init();
    void burst(const ParticleDesc& d, const Vec3& position, int count);

    // Emisor continuo: devuelve un id. followEntity >= 0 lo pega a una entidad.
    int addEmitter(const ParticleDesc& d, const Vec3& position, float ratePerSecond, int followEntity);
    void setEmitterPosition(int id, const Vec3& p);
    void setEmitterActive(int id, bool active);
    void removeEmitter(int id);
    void removeEmittersFollowing(int entity);
    void clear();

    void update(float dt, const Scene& scene);
    void render(const Mat4& viewProj, const Vec3& right, const Vec3& up);

    size_t count() const { return particles_.size(); }

private:
    struct Particle {
        Vec3 pos, vel;
        float age, life, rot, spin;
        uint32_t desc;  // indice en descs_
    };
    struct Emitter {
        bool alive = false, active = true;
        uint32_t desc = 0;
        Vec3 position;
        float rate = 10, accum = 0;
        int follow = -1;
    };

    uint32_t storeDesc(const ParticleDesc& d);
    void spawn(uint32_t desc, const Vec3& pos);
    float rnd() { return dist_(rng_); }  // -1..1

    std::vector<ParticleDesc> descs_;
    std::vector<Particle> particles_;
    std::vector<Emitter> emitters_;
    std::vector<float> verts_;
    Shader shader_;
    GLuint vao_ = 0, vbo_ = 0;
    std::mt19937 rng_{1234};
    std::uniform_real_distribution<float> dist_{-1.0f, 1.0f};
    static constexpr size_t kMax = 30000;
};

}  // namespace nioro
