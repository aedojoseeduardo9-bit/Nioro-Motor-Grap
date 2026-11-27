#include "nioro/physics/Physics.h"

#include <algorithm>
#include <cmath>

#include "nioro/scene/Scene.h"

namespace nioro {

int PhysicsWorld::add(int entity, const BodyDesc& desc) {
    int existing = bodyOfEntity(entity);
    if (existing >= 0) {
        bodies_[existing].desc = desc;
        return existing;
    }
    Body b;
    b.alive = true;
    b.entity = entity;
    b.desc = desc;
    for (size_t i = 0; i < bodies_.size(); ++i)
        if (!bodies_[i].alive) { bodies_[i] = b; return static_cast<int>(i); }
    bodies_.push_back(b);
    return static_cast<int>(bodies_.size() - 1);
}

void PhysicsWorld::remove(int id) {
    if (id >= 0 && id < static_cast<int>(bodies_.size())) bodies_[id].alive = false;
}

void PhysicsWorld::removeEntity(int entity) { remove(bodyOfEntity(entity)); }

void PhysicsWorld::clear() {
    bodies_.clear();
    contacts_.clear();
}

Body* PhysicsWorld::body(int id) {
    if (id < 0 || id >= static_cast<int>(bodies_.size()) || !bodies_[id].alive) return nullptr;
    return &bodies_[id];
}

int PhysicsWorld::bodyOfEntity(int entity) const {
    for (size_t i = 0; i < bodies_.size(); ++i)
        if (bodies_[i].alive && bodies_[i].entity == entity) return static_cast<int>(i);
    return -1;
}

PhysicsWorld::Shape PhysicsWorld::shapeOf(const Body& b, const Scene& scene) const {
    const Entity* e = scene.get(b.entity);
    Shape s{};
    Vec3 sc = e->scale;
    BodyShape kind = b.desc.shape;
    if (kind == BodyShape::Auto)
        kind = (e->mesh == MeshType::Sphere || e->mesh == MeshType::Disc) ? BodyShape::Sphere : BodyShape::Box;
    s.sphere = kind == BodyShape::Sphere;
    s.center = e->position + b.desc.offset;
    if (s.sphere) {
        s.radius = b.desc.size.x > 0 ? b.desc.size.x * 0.5f
                                     : 0.5f * std::max(std::fabs(sc.x), std::max(std::fabs(sc.y), std::fabs(sc.z)));
        if (e->mesh == MeshType::Disc && b.desc.size.x <= 0) s.radius = 0.5f * std::max(std::fabs(sc.x), std::fabs(sc.y));
    } else {
        Vec3 size = b.desc.size;
        if (size.x <= 0) size = Vec3(std::fabs(sc.x), std::fabs(sc.y), std::fabs(sc.z));
        if (e->mesh == MeshType::Plane && b.desc.size.x <= 0) {
            size.y = 0.2f;
            s.center.y -= 0.1f;
        }
        if ((e->mesh == MeshType::Quad || e->mesh == MeshType::Disc) && b.desc.size.x <= 0) size.z = 1.0f;
        s.half = size * 0.5f;
    }
    return s;
}

namespace {
// Normal y penetracion de A contra B (normal apunta de B hacia A).
bool collide(bool aSphere, const Vec3& ac, const Vec3& ah, float ar, bool bSphere, const Vec3& bc, const Vec3& bh,
             float br, Vec3& normal, float& depth) {
    if (aSphere && bSphere) {
        Vec3 d = ac - bc;
        float dist = length(d), r = ar + br;
        if (dist >= r) return false;
        normal = dist > 1e-6f ? d * (1.0f / dist) : Vec3(0, 1, 0);
        depth = r - dist;
        return true;
    }
    if (!aSphere && !bSphere) {
        Vec3 d = ac - bc;
        float ox = ah.x + bh.x - std::fabs(d.x), oy = ah.y + bh.y - std::fabs(d.y), oz = ah.z + bh.z - std::fabs(d.z);
        if (ox <= 0 || oy <= 0 || oz <= 0) return false;
        if (ox < oy && ox < oz) { normal = Vec3(d.x < 0 ? -1.0f : 1.0f, 0, 0); depth = ox; }
        else if (oy < oz) { normal = Vec3(0, d.y < 0 ? -1.0f : 1.0f, 0); depth = oy; }
        else { normal = Vec3(0, 0, d.z < 0 ? -1.0f : 1.0f); depth = oz; }
        return true;
    }
    // Esfera contra caja.
    bool flip = !aSphere;
    const Vec3& sc = flip ? bc : ac;
    float sr = flip ? br : ar;
    const Vec3& cc = flip ? ac : bc;
    const Vec3& ch = flip ? ah : bh;
    Vec3 closest(std::clamp(sc.x, cc.x - ch.x, cc.x + ch.x), std::clamp(sc.y, cc.y - ch.y, cc.y + ch.y),
                 std::clamp(sc.z, cc.z - ch.z, cc.z + ch.z));
    Vec3 d = sc - closest;
    float dist = length(d);
    Vec3 n;
    if (dist > 1e-6f) {
        if (dist >= sr) return false;
        n = d * (1.0f / dist);
        depth = sr - dist;
    } else {
        // El centro de la esfera esta dentro de la caja: sale por la cara mas cercana.
        Vec3 rel = sc - cc;
        float px = ch.x - std::fabs(rel.x), py = ch.y - std::fabs(rel.y), pz = ch.z - std::fabs(rel.z);
        if (px < py && px < pz) { n = Vec3(rel.x < 0 ? -1.0f : 1.0f, 0, 0); depth = px + sr; }
        else if (py < pz) { n = Vec3(0, rel.y < 0 ? -1.0f : 1.0f, 0); depth = py + sr; }
        else { n = Vec3(0, 0, rel.z < 0 ? -1.0f : 1.0f); depth = pz + sr; }
    }
    normal = flip ? -n : n;
    return true;
}
}  // namespace

void PhysicsWorld::solve(int ai, int bi, Scene& scene, float dt) {
    (void)dt;
    Body& a = bodies_[ai];
    Body& b = bodies_[bi];
    Shape sa = shapeOf(a, scene), sb = shapeOf(b, scene);
    Vec3 n;
    float depth;
    if (!collide(sa.sphere, sa.center, sa.half, sa.radius, sb.sphere, sb.center, sb.half, sb.radius, n, depth)) return;
    contacts_.emplace_back(a.entity, b.entity);
    if (a.desc.trigger || b.desc.trigger) return;

    bool aMoves = a.desc.mass > 0 && !a.desc.kinematic;
    bool bMoves = b.desc.mass > 0 && !b.desc.kinematic;
    if (!aMoves && !bMoves) return;
    float ia = aMoves ? 1.0f / a.desc.mass : 0.0f, ib = bMoves ? 1.0f / b.desc.mass : 0.0f;
    float total = ia + ib;

    // Separar (correccion de posicion).
    Entity* ea = scene.get(a.entity);
    Entity* eb = scene.get(b.entity);
    float slop = 0.001f;
    Vec3 corr = n * (std::max(depth - slop, 0.0f) / total);
    if (aMoves) ea->position += corr * ia;
    if (bMoves) eb->position += -corr * ib;

    // Velocidad relativa: rebote y friccion.
    Vec3 va = a.desc.kinematic ? Vec3(0, 0, 0) : a.velocity;
    Vec3 vb = b.desc.kinematic ? Vec3(0, 0, 0) : b.velocity;
    Vec3 rv = va - vb;
    float vn = dot(rv, n);
    if (vn < 0) {
        float e = std::max(a.desc.bounce, b.desc.bounce);
        float j = -(1.0f + e) * vn / total;
        Vec3 impulse = n * j;
        if (aMoves) a.velocity += impulse * ia;
        if (bMoves) b.velocity += -impulse * ib;
        // Friccion
        Vec3 tangent = rv - n * vn;
        float tl = length(tangent);
        if (tl > 1e-5f) {
            tangent = tangent * (1.0f / tl);
            float mu = std::sqrt(a.desc.friction * b.desc.friction);
            float jt = std::min(tl / total, std::fabs(j) * mu * 4.0f);
            if (aMoves) a.velocity += tangent * (-jt * ia);
            if (bMoves) b.velocity += tangent * (jt * ib);
        }
    }
    // Suelo: la normal apunta hacia arriba para quien esta encima.
    if (n.y > 0.6f) { a.onGround = true; a.groundNormal = n; }
    if (-n.y > 0.6f) { b.onGround = true; b.groundNormal = -n; }
}

void PhysicsWorld::step(float dt, Scene& scene) {
    contacts_.clear();
    if (dt <= 0) return;
    // Pasos pequenos para que nada atraviese paredes finas.
    int sub = std::clamp(static_cast<int>(std::ceil(dt / (1.0f / 120.0f))), 1, 8);
    float h = dt / sub;
    for (Body& b : bodies_)
        if (b.alive && !scene.get(b.entity)) b.alive = false;

    std::vector<std::pair<int, int>> stepContacts;
    for (int s = 0; s < sub; ++s) {
        for (Body& b : bodies_) {
            if (!b.alive) continue;
            b.onGround = false;
            Entity* e = scene.get(b.entity);
            bool dynamic = b.desc.mass > 0 && !b.desc.kinematic;
            if (dynamic && !b.desc.trigger) b.velocity += gravity * (b.desc.gravityScale * h);
            if (b.desc.lockZ) b.velocity.z = 0;
            if (dynamic || b.desc.kinematic) e->position += b.velocity * h;
        }
        for (size_t i = 0; i < bodies_.size(); ++i) {
            if (!bodies_[i].alive) continue;
            for (size_t j = i + 1; j < bodies_.size(); ++j) {
                if (!bodies_[j].alive) continue;
                bool iStatic = bodies_[i].desc.mass <= 0 || bodies_[i].desc.kinematic;
                bool jStatic = bodies_[j].desc.mass <= 0 || bodies_[j].desc.kinematic;
                if (iStatic && jStatic && !bodies_[i].desc.trigger && !bodies_[j].desc.trigger) continue;
                solve(static_cast<int>(i), static_cast<int>(j), scene, h);
            }
        }
        stepContacts.insert(stepContacts.end(), contacts_.begin(), contacts_.end());
        contacts_.clear();
    }
    // Sin repetidos.
    for (auto& p : stepContacts)
        if (p.first > p.second) std::swap(p.first, p.second);
    std::sort(stepContacts.begin(), stepContacts.end());
    stepContacts.erase(std::unique(stepContacts.begin(), stepContacts.end()), stepContacts.end());
    contacts_ = std::move(stepContacts);
}

int PhysicsWorld::raycast(const Scene& scene, const Vec3& origin, const Vec3& dirIn, float maxDist, float& hitDist) const {
    Vec3 dir = normalize(dirIn);
    int best = -1;
    hitDist = maxDist;
    for (const Body& b : bodies_) {
        if (!b.alive || b.desc.trigger || !scene.get(b.entity)) continue;
        Shape s = shapeOf(b, scene);
        float t = -1;
        if (s.sphere) {
            Vec3 oc = origin - s.center;
            float bq = dot(oc, dir), c = dot(oc, oc) - s.radius * s.radius;
            float disc = bq * bq - c;
            if (disc >= 0) {
                t = -bq - std::sqrt(disc);
                if (t < 0) t = -bq + std::sqrt(disc);
            }
        } else {
            float tmin = 0, tmax = maxDist;
            const float o[3] = {origin.x, origin.y, origin.z}, d[3] = {dir.x, dir.y, dir.z};
            const float lo[3] = {s.center.x - s.half.x, s.center.y - s.half.y, s.center.z - s.half.z};
            const float hi[3] = {s.center.x + s.half.x, s.center.y + s.half.y, s.center.z + s.half.z};
            bool hit = true;
            for (int k = 0; k < 3 && hit; ++k) {
                if (std::fabs(d[k]) < 1e-8f) {
                    if (o[k] < lo[k] || o[k] > hi[k]) hit = false;
                } else {
                    float t1 = (lo[k] - o[k]) / d[k], t2 = (hi[k] - o[k]) / d[k];
                    if (t1 > t2) std::swap(t1, t2);
                    tmin = std::max(tmin, t1);
                    tmax = std::min(tmax, t2);
                    if (tmin > tmax) hit = false;
                }
            }
            if (hit) t = tmin;
        }
        if (t >= 0 && t < hitDist) {
            hitDist = t;
            best = b.entity;
        }
    }
    return best;
}

}  // namespace nioro
