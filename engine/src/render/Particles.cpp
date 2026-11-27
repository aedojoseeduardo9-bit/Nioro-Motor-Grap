#include "nioro/render/Particles.h"

#include <cmath>

#include "nioro/scene/Scene.h"

namespace nioro {

namespace {
const char* kVs = R"(#version 300 es
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec4 aColor;
layout(location = 3) in float aShape;
uniform mat4 uViewProj;
out vec2 vUV;
out vec4 vColor;
flat out int vShape;
void main() {
    vUV = aUV;
    vColor = aColor;
    vShape = int(aShape + 0.5);
    gl_Position = uViewProj * vec4(aPos, 1.0);
}
)";
// Formas dibujadas con matematicas, sin texturas.
const char* kFs = R"(#version 300 es
precision mediump float;
in vec2 vUV;
in vec4 vColor;
flat in int vShape;
out vec4 fragColor;
void main() {
    vec2 p = vUV * 2.0 - 1.0;
    float r = length(p);
    float a = 1.0;
    if (vShape == 0) {            // suave
        a = pow(max(1.0 - r, 0.0), 1.6);
    } else if (vShape == 1) {     // circulo
        a = 1.0 - smoothstep(0.85, 1.0, r);
    } else if (vShape == 2) {     // cuadrado
        a = 1.0;
    } else if (vShape == 3) {     // estrella de 5 puntas
        float ang = atan(p.y, p.x);
        float k = 0.55 + 0.45 * pow(abs(cos(ang * 2.5)), 3.0);
        a = 1.0 - smoothstep(k - 0.08, k, r);
    } else if (vShape == 4) {     // corazon
        vec2 q = vec2(p.x, -p.y * 1.1 + 0.25);
        float h = pow(q.x * q.x + q.y * q.y - 0.45, 3.0) - q.x * q.x * q.y * q.y * q.y;
        a = 1.0 - smoothstep(-0.02, 0.0, h);
    } else if (vShape == 5) {     // anillo
        a = smoothstep(0.6, 0.7, r) * (1.0 - smoothstep(0.9, 1.0, r));
    }
    if (a <= 0.003) discard;
    fragColor = vec4(vColor.rgb, vColor.a * a);
}
)";
constexpr int kFloats = 10;  // pos3 uv2 color4 shape1
}  // namespace

bool ParticleSystem::init() {
    if (!shader_.compile(kVs, kFs)) return false;
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    const GLsizei stride = kFloats * sizeof(float);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(5 * sizeof(float)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride, reinterpret_cast<void*>(9 * sizeof(float)));
    glBindVertexArray(0);
    return true;
}

uint32_t ParticleSystem::storeDesc(const ParticleDesc& d) {
    // Reutiliza descripciones que ya no usa nadie para no crecer sin limite.
    if (descs_.size() > 4096 && particles_.empty()) {
        bool anyEmitter = false;
        for (const auto& e : emitters_) anyEmitter |= e.alive;
        if (!anyEmitter) descs_.clear();
    }
    descs_.push_back(d);
    return static_cast<uint32_t>(descs_.size() - 1);
}

void ParticleSystem::spawn(uint32_t di, const Vec3& pos) {
    if (particles_.size() >= kMax) return;
    const ParticleDesc& d = descs_[di];
    Vec3 dir = normalize(d.direction);
    Vec3 r(rnd(), rnd(), d.flat2D ? 0.0f : rnd());
    Vec3 v = normalize(dir * (1.0f - d.spread) + normalize(r) * d.spread);
    if (length(v) < 1e-4f) v = dir;
    float speed = d.speed * (1.0f + rnd() * d.speedRandom);
    Particle p;
    p.pos = pos + Vec3(rnd() * d.area.x, rnd() * d.area.y, rnd() * d.area.z) * 0.5f;
    p.vel = v * speed;
    p.age = 0;
    p.life = d.life * (1.0f + rnd() * d.lifeRandom);
    if (p.life < 0.02f) p.life = 0.02f;
    p.rot = rnd() * kPi;
    p.spin = d.spin * (0.5f + 0.5f * rnd());
    p.desc = di;
    particles_.push_back(p);
}

void ParticleSystem::burst(const ParticleDesc& d, const Vec3& position, int count) {
    uint32_t di = storeDesc(d);
    for (int i = 0; i < count; ++i) spawn(di, position);
}

int ParticleSystem::addEmitter(const ParticleDesc& d, const Vec3& position, float rate, int follow) {
    Emitter e;
    e.alive = true;
    e.desc = storeDesc(d);
    e.position = position;
    e.rate = rate;
    e.follow = follow;
    for (size_t i = 0; i < emitters_.size(); ++i)
        if (!emitters_[i].alive) { emitters_[i] = e; return static_cast<int>(i); }
    emitters_.push_back(e);
    return static_cast<int>(emitters_.size() - 1);
}

void ParticleSystem::setEmitterPosition(int id, const Vec3& p) {
    if (id >= 0 && id < static_cast<int>(emitters_.size())) emitters_[id].position = p;
}
void ParticleSystem::setEmitterActive(int id, bool a) {
    if (id >= 0 && id < static_cast<int>(emitters_.size())) emitters_[id].active = a;
}
void ParticleSystem::removeEmitter(int id) {
    if (id >= 0 && id < static_cast<int>(emitters_.size())) emitters_[id].alive = false;
}
void ParticleSystem::removeEmittersFollowing(int entity) {
    for (Emitter& e : emitters_)
        if (e.follow == entity) e.alive = false;
}

void ParticleSystem::clear() {
    particles_.clear();
    emitters_.clear();
    descs_.clear();
}

void ParticleSystem::update(float dt, const Scene& scene) {
    for (Emitter& e : emitters_) {
        if (!e.alive || !e.active) continue;
        Vec3 pos = e.position;
        if (e.follow >= 0) {
            const Entity* ent = scene.get(e.follow);
            if (!ent) { e.alive = false; continue; }
            pos = ent->position + e.position;
            if (!ent->visible) continue;
        }
        e.accum += e.rate * dt;
        while (e.accum >= 1.0f) {
            spawn(e.desc, pos);
            e.accum -= 1.0f;
        }
    }
    for (size_t i = 0; i < particles_.size();) {
        Particle& p = particles_[i];
        p.age += dt;
        if (p.age >= p.life) {
            p = particles_.back();
            particles_.pop_back();
            continue;
        }
        const ParticleDesc& d = descs_[p.desc];
        p.vel += d.gravity * dt;
        if (d.drag > 0) p.vel = p.vel * std::max(0.0f, 1.0f - d.drag * dt);
        p.pos += p.vel * dt;
        p.rot += p.spin * dt;
        ++i;
    }
}

void ParticleSystem::render(const Mat4& viewProj, const Vec3& right, const Vec3& up) {
    if (particles_.empty()) return;
    for (int pass = 0; pass < 2; ++pass) {
        bool additive = pass == 1;
        verts_.clear();
        for (const Particle& p : particles_) {
            const ParticleDesc& d = descs_[p.desc];
            if (d.additive != additive) continue;
            float t = p.age / p.life;
            float size = mixf(d.size, d.sizeEnd, t) * 0.5f;
            Vec3 c(mixf(d.color.x, d.colorEnd.x, t), mixf(d.color.y, d.colorEnd.y, t), mixf(d.color.z, d.colorEnd.z, t));
            float a = mixf(d.alpha, d.alphaEnd, t);
            float cs = std::cos(p.rot), sn = std::sin(p.rot);
            Vec3 rx = (right * cs + up * sn) * size, ry = (up * cs - right * sn) * size;
            const Vec3 corners[4] = {p.pos - rx - ry, p.pos + rx - ry, p.pos + rx + ry, p.pos - rx + ry};
            const float uv[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
            const int idx[6] = {0, 1, 2, 0, 2, 3};
            for (int k : idx)
                verts_.insert(verts_.end(), {corners[k].x, corners[k].y, corners[k].z, uv[k][0], uv[k][1], c.x, c.y, c.z,
                                             a, static_cast<float>(d.shape)});
        }
        if (verts_.empty()) continue;
        glEnable(GL_BLEND);
        if (additive) glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        else glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        shader_.use();
        shader_.set("uViewProj", viewProj);
        glBindVertexArray(vao_);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        glBufferData(GL_ARRAY_BUFFER, verts_.size() * sizeof(float), verts_.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(verts_.size() / kFloats));
        glBindVertexArray(0);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glEnable(GL_CULL_FACE);
    }
}

}  // namespace nioro
