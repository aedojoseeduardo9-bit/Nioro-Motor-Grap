#include "nioro/render/Renderer.h"

#include <algorithm>

#include "nioro/core/Log.h"
#include "nioro/material/MaterialLibrary.h"

namespace nioro {

namespace {

// ---------------------------------------------------------------------------
// Shader PBR con materiales procedurales (todo se calcula en la GPU).
// ---------------------------------------------------------------------------
const char* kPbrVertex = R"(#version 300 es
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;

uniform mat4 uModel;
uniform vec4 uUVRect;
uniform mat4 uViewProj;
uniform mat3 uNormalMat;
uniform vec3 uObjectScale;

out vec3 vWorldPos;
out vec3 vNormal;
out vec3 vLocalPos;
out vec3 vLocalNormal;
out vec2 vUV;

void main() {
    vUV = uUVRect.xy + aUV * uUVRect.zw;
    vec4 world = uModel * vec4(aPosition, 1.0);
    vWorldPos = world.xyz;
    vNormal = normalize(uNormalMat * aNormal);
    vLocalPos = aPosition * uObjectScale;
    vLocalNormal = aNormal;
    gl_Position = uViewProj * world;
}
)";

const char* kPbrFragment = R"(#version 300 es
precision highp float;

in vec3 vWorldPos;
in vec3 vNormal;
in vec3 vLocalPos;
in vec3 vLocalNormal;
in vec2 vUV;
out vec4 fragColor;

uniform sampler2D uTexture;
uniform int uHasTexture;
uniform float uAlpha;

uniform vec3 uBaseColor;
uniform vec3 uSecondColor;
uniform vec3 uEmissive;
uniform vec3 uTint;
uniform float uMetallic;
uniform float uRoughness;
uniform float uPatternScale;
uniform float uWear;
uniform int uPattern;
uniform int uUnlit;

uniform vec3 uCameraPos;
uniform vec3 uLightDir;     // hacia la luz
uniform vec3 uLightColor;
uniform vec3 uSkyTop;
uniform vec3 uSkyHorizon;
uniform vec3 uGround;
uniform float uAmbient;
uniform float uFogDensity;
uniform float uExposure;

const float PI = 3.14159265;

// --- Ruido -----------------------------------------------------------------
float hash13(vec3 p) {
    p = fract(p * 0.1031);
    p += dot(p, p.zyx + 31.32);
    return fract((p.x + p.y) * p.z);
}
float hash12(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}
float noise3(vec3 p) {
    vec3 i = floor(p);
    vec3 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float n000 = hash13(i);
    float n100 = hash13(i + vec3(1, 0, 0));
    float n010 = hash13(i + vec3(0, 1, 0));
    float n110 = hash13(i + vec3(1, 1, 0));
    float n001 = hash13(i + vec3(0, 0, 1));
    float n101 = hash13(i + vec3(1, 0, 1));
    float n011 = hash13(i + vec3(0, 1, 1));
    float n111 = hash13(i + vec3(1, 1, 1));
    return mix(mix(mix(n000, n100, f.x), mix(n010, n110, f.x), f.y),
               mix(mix(n001, n101, f.x), mix(n011, n111, f.x), f.y), f.z);
}
float fbm(vec3 p) {
    float v = 0.0, a = 0.5;
    for (int i = 0; i < 5; ++i) {
        v += a * noise3(p);
        p = p * 2.03 + vec3(1.7, 9.2, 3.1);
        a *= 0.5;
    }
    return v;
}

// Coordenadas 2D segun la cara dominante (para ladrillos, baldosas, tela...).
vec2 planarUV(vec3 p, vec3 n) {
    vec3 a = abs(n);
    if (a.x > a.y && a.x > a.z) return p.zy;
    if (a.y > a.z) return p.xz;
    return p.xy;
}

// --- Patrones --------------------------------------------------------------
// Devuelve albedo y modifica rugosidad/metalico.
vec3 evalPattern(vec3 p, vec3 n, inout float rough, inout float metal) {
    float s = uPatternScale;
    vec3 c1 = uBaseColor;
    vec3 c2 = uSecondColor;

    if (uPattern == 1) {            // Ruido (piedra, tierra, hormigon...)
        float v = fbm(p * s * 2.0);
        float speck = step(0.82, noise3(p * s * 18.0));
        rough += (v - 0.5) * 0.2;
        return mix(mix(c2, c1, smoothstep(0.3, 0.7, v)), c2 * 0.7, speck * 0.5);
    }
    if (uPattern == 2) {            // Madera
        vec3 q = p * s;
        float r = length(q.xz * 3.0) + fbm(q * 1.5) * 0.9;
        float rings = fract(r * 2.5);
        float t = smoothstep(0.0, 0.6, rings) * smoothstep(1.0, 0.6, rings);
        float grain = fbm(vec3(q.x * 2.0, q.y * 40.0, q.z * 2.0));
        return mix(c2, c1, t * 0.8 + grain * 0.2);
    }
    if (uPattern == 3) {            // Marmol
        vec3 q = p * s * 1.5;
        float v = abs(sin(q.x * 2.0 + q.y + fbm(q * 1.3) * 7.0));
        float vein = 1.0 - smoothstep(0.0, 0.12, v);
        float soft = 1.0 - smoothstep(0.0, 0.5, v);
        return mix(c1, c2, clamp(vein + soft * 0.25, 0.0, 1.0));
    }
    if (uPattern == 4) {            // Ladrillo / tarima
        vec2 uv = planarUV(p, n) * s * vec2(2.0, 4.0);
        float row = floor(uv.y);
        if (mod(row, 2.0) > 0.5) uv.x += 0.5;
        vec2 cell = floor(uv);
        vec2 f = fract(uv);
        float m = 0.04;
        float mortar = 1.0 - step(m, f.x) * step(m * 2.0, f.y);
        float var = hash12(cell);
        vec3 brick = c1 * (0.8 + 0.4 * var) * (0.9 + 0.2 * fbm(p * s * 6.0));
        rough += mortar * 0.15;
        return mix(brick, c2, mortar);
    }
    if (uPattern == 5) {            // Baldosas
        vec2 uv = planarUV(p, n) * s * 2.0;
        vec2 cell = floor(uv);
        vec2 f = fract(uv);
        float g = 0.03;
        float grout = 1.0 - step(g, f.x) * step(g, f.y) * step(f.x, 1.0 - g) * step(f.y, 1.0 - g);
        float var = hash12(cell);
        rough += grout * 0.5;
        return mix(c1 * (0.95 + 0.1 * var), c2, grout);
    }
    if (uPattern == 6) {            // Tela
        vec2 uv = planarUV(p, n) * s * 60.0;
        float w = sin(uv.x) * sin(uv.y);
        float thread = smoothstep(-1.0, 1.0, w);
        float fuzz = noise3(p * s * 90.0);
        return mix(c1, c2, thread * 0.35 + fuzz * 0.1);
    }
    if (uPattern == 7) {            // Metal cepillado
        float streak = noise3(vec3(p.x * s * 1.5, p.y * s * 220.0, p.z * s * 220.0));
        rough += (streak - 0.5) * 0.2;
        return c1 * (0.88 + 0.2 * streak);
    }
    if (uPattern == 8) {            // Oxido
        float amount = 0.3 + uWear * 0.55;
        float v = fbm(p * s * 2.0);
        float m = smoothstep(1.0 - amount - 0.08, 1.0 - amount + 0.08, v);
        vec3 rust = c1 * (0.7 + 0.6 * fbm(p * s * 9.0));
        metal *= 1.0 - m;
        rough = mix(0.3, rough, m);
        return mix(c2, rust, m);
    }
    if (uPattern == 9) {            // Sarga (fibra de carbono)
        vec2 uv = planarUV(p, n) * s * 24.0;
        vec2 cell = floor(uv);
        vec2 f = fract(uv);
        bool alt = mod(cell.x + cell.y, 2.0) > 0.5;
        float t = alt ? f.x : f.y;
        float shade = 0.5 + 0.5 * sin(t * PI);
        return mix(c1, c2, shade * 0.6);
    }
    return c1;                      // Liso
}

// --- Iluminacion PBR (Cook-Torrance GGX) -----------------------------------
float distributionGGX(float NdotH, float a) {
    float a2 = a * a;
    float d = NdotH * NdotH * (a2 - 1.0) + 1.0;
    return a2 / (PI * d * d);
}
float geometrySmith(float NdotV, float NdotL, float rough) {
    float k = (rough + 1.0) * (rough + 1.0) / 8.0;
    float gv = NdotV / (NdotV * (1.0 - k) + k);
    float gl = NdotL / (NdotL * (1.0 - k) + k);
    return gv * gl;
}
vec3 fresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}
vec3 fresnelRough(float cosTheta, vec3 F0, float rough) {
    return F0 + (max(vec3(1.0 - rough), F0) - F0) * pow(1.0 - cosTheta, 5.0);
}
vec3 skyColor(vec3 dir) {
    float h = dir.y;
    if (h >= 0.0) return mix(uSkyHorizon, uSkyTop, pow(h, 0.6));
    return mix(uSkyHorizon, uGround, pow(-h, 0.4));
}
vec3 acesTonemap(vec3 x) {
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main() {
    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing) N = -N;
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 L = normalize(uLightDir);
    vec3 H = normalize(V + L);

    float rough = uRoughness;
    float metal = uMetallic;
    vec3 albedo;
    float alpha = uAlpha;
    if (uHasTexture == 1) {
        vec4 tex = texture(uTexture, vUV);
        alpha *= tex.a;
        if (alpha < 0.01) discard;
        vec3 texLin = pow(tex.rgb, vec3(2.2));
        albedo = (uUnlit == 1 ? texLin : evalPattern(vLocalPos, vLocalNormal, rough, metal) * texLin) * uTint;
    } else {
        albedo = evalPattern(vLocalPos, vLocalNormal, rough, metal) * uTint;
    }

    // Envejecimiento: suciedad en zonas, mas rugosidad, menos brillo metalico.
    if (uWear > 0.0) {
        float dirt = smoothstep(0.35, 0.8, fbm(vLocalPos * 1.7 + 4.0)) * uWear;
        float scratch = step(0.93, noise3(vLocalPos * vec3(40.0, 3.0, 40.0))) * uWear;
        albedo *= 1.0 - 0.55 * dirt;
        albedo = mix(albedo, albedo * 1.3 + 0.05, scratch * 0.4);
        rough = rough + 0.3 * uWear * (0.5 + dirt);
        metal *= 1.0 - 0.4 * dirt;
    }
    if (uUnlit == 1) {
        fragColor = vec4(pow(clamp(albedo + uEmissive * 0.15, 0.0, 1.0), vec3(1.0 / 2.2)), alpha);
        return;
    }
    rough = clamp(rough, 0.04, 1.0);
    metal = clamp(metal, 0.0, 1.0);

    vec3 F0 = mix(vec3(0.04), albedo, metal);
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 1e-4);
    float NdotH = max(dot(N, H), 0.0);
    float a = rough * rough;

    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);
    float D = distributionGGX(NdotH, a);
    float G = geometrySmith(NdotV, NdotL, rough);
    vec3 specular = D * G * F / (4.0 * NdotV * max(NdotL, 1e-4) + 1e-4);
    vec3 kd = (1.0 - F) * (1.0 - metal);
    vec3 direct = (kd * albedo / PI + specular) * uLightColor * NdotL;

    // Luz ambiente: cielo/suelo (hemisferica) + reflejo aproximado del cielo.
    vec3 Fa = fresnelRough(NdotV, F0, rough);
    vec3 irradiance = mix(uGround, uSkyTop, N.y * 0.5 + 0.5) * 0.6 + uSkyHorizon * 0.4;
    vec3 R = reflect(-V, N);
    vec3 env = mix(skyColor(R), irradiance, rough * rough);
    vec3 ambient = ((1.0 - Fa) * (1.0 - metal) * albedo * irradiance + Fa * env) * uAmbient;

    vec3 color = direct + ambient + uEmissive * uTint;

    if (uFogDensity > 0.0) {
        float dist = length(uCameraPos - vWorldPos);
        float fog = 1.0 - exp(-dist * uFogDensity);
        color = mix(color, skyColor(-V), fog);
    }

    color = acesTonemap(color * uExposure);
    fragColor = vec4(pow(color, vec3(1.0 / 2.2)), alpha);
}
)";

// ---------------------------------------------------------------------------
// Cielo: triangulo a pantalla completa con degradado y sol.
// ---------------------------------------------------------------------------
const char* kSkyVertex = R"(#version 300 es
out vec2 vNdc;
void main() {
    vec2 p = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2)) * 2.0 - 1.0;
    vNdc = p;
    gl_Position = vec4(p, 1.0, 1.0);
}
)";

const char* kSkyFragment = R"(#version 300 es
precision highp float;
in vec2 vNdc;
out vec4 fragColor;
uniform mat4 uInvViewProj;
uniform vec3 uCameraPos;
uniform vec3 uSkyTop;
uniform vec3 uSkyHorizon;
uniform vec3 uGround;
uniform vec3 uLightDir;
uniform vec3 uLightColor;
uniform float uExposure;
uniform int uSolid;
uniform vec3 uBackground;

vec3 acesTonemap(vec3 x) {
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}
void main() {
    if (uSolid == 1) { fragColor = vec4(uBackground, 1.0); return; }
    vec4 far = uInvViewProj * vec4(vNdc, 1.0, 1.0);
    vec3 dir = normalize(far.xyz / far.w - uCameraPos);
    float h = dir.y;
    vec3 c = h >= 0.0 ? mix(uSkyHorizon, uSkyTop, pow(h, 0.6)) : mix(uSkyHorizon, uGround, pow(-h, 0.4));
    float sun = max(dot(dir, normalize(uLightDir)), 0.0);
    c += uLightColor * (pow(sun, 900.0) * 6.0 + pow(sun, 12.0) * 0.08);
    c = acesTonemap(c * uExposure * 1.1);
    fragColor = vec4(pow(c, vec3(1.0 / 2.2)), 1.0);
}
)";

}  // namespace

bool Renderer::init() {
    if (!pbr_.compile(kPbrVertex, kPbrFragment)) return false;
    if (!sky_.compile(kSkyVertex, kSkyFragment)) return false;
    glGenVertexArrays(1, &skyVao_);

    meshes_[static_cast<size_t>(MeshType::Cube)] = std::make_unique<Mesh>(shapes::cube());
    meshes_[static_cast<size_t>(MeshType::Sphere)] = std::make_unique<Mesh>(shapes::sphere());
    meshes_[static_cast<size_t>(MeshType::Plane)] = std::make_unique<Mesh>(shapes::plane(1.0f, 8));
    meshes_[static_cast<size_t>(MeshType::Cylinder)] = std::make_unique<Mesh>(shapes::cylinder());
    meshes_[static_cast<size_t>(MeshType::Cone)] = std::make_unique<Mesh>(shapes::cone());
    meshes_[static_cast<size_t>(MeshType::Torus)] = std::make_unique<Mesh>(shapes::torus());
    meshes_[static_cast<size_t>(MeshType::Quad)] = std::make_unique<Mesh>(shapes::quad());
    meshes_[static_cast<size_t>(MeshType::Disc)] = std::make_unique<Mesh>(shapes::disc());
    meshes_[static_cast<size_t>(MeshType::Ring)] = std::make_unique<Mesh>(shapes::torus(0.5f, 0.035f, 96, 16));

    Image whiteImg;
    whiteImg.width = whiteImg.height = 1;
    whiteImg.rgba = {255, 255, 255, 255};
    white_ = std::make_unique<Texture>();
    white_->create(whiteImg, true);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);

    const char* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    const char* gpu = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    NIORO_INFO(std::string("GPU: ") + (gpu ? gpu : "?") + " | " + (version ? version : "?"));
    return true;
}

void Renderer::resize(int width, int height) {
    width_ = width > 0 ? width : 1;
    height_ = height > 0 ? height : 1;
}

const Material& Renderer::material(const MaterialLibrary& lib, uint32_t id) {
    auto it = materialCache_.find(id);
    if (it != materialCache_.end()) return it->second;
    if (materialCache_.size() > 4096) materialCache_.clear();
    return materialCache_.emplace(id, lib.get(id)).first->second;
}

const Mesh* Renderer::meshFor(const Entity& e) {
    if (e.mesh != MeshType::Arc) return meshes_[static_cast<size_t>(e.mesh)].get();
    int deg = static_cast<int>(e.arcDegrees + 0.5f);
    if (deg < 1) deg = 1;
    if (deg > 360) deg = 360;
    auto it = arcMeshes_.find(deg);
    if (it != arcMeshes_.end()) return it->second.get();
    return arcMeshes_.emplace(deg, std::make_unique<Mesh>(shapes::arc(static_cast<float>(deg)))).first->second.get();
}

int Renderer::addTexture(const Image& img, bool pixelArt) {
    auto t = std::make_unique<Texture>();
    if (!t->create(img, pixelArt)) return -1;
    textures_.push_back(std::move(t));
    return static_cast<int>(textures_.size()) - 1;
}

const Texture* Renderer::texture(int id) const {
    if (id < 0 || id >= static_cast<int>(textures_.size())) return nullptr;
    return textures_[id].get();
}

void Renderer::drawEntity(const Entity& e, const MaterialLibrary& materials) {
    const Mesh* mesh = meshFor(e);
    if (!mesh) return;
    bool flat = e.mesh == MeshType::Quad || e.mesh == MeshType::Disc || e.mesh == MeshType::Arc ||
                e.mesh == MeshType::Plane;
    if (flat) glDisable(GL_CULL_FACE);
    else glEnable(GL_CULL_FACE);

    Mat4 rot = Mat4::rotationEuler(e.rotation);
    Mat4 model = Mat4::translation(e.position) * rot * Mat4::scale(e.scale);
    // Matriz de normales = R * S^-1 (inversa transpuesta de R*S).
    Vec3 inv(e.scale.x != 0 ? 1.0f / e.scale.x : 0, e.scale.y != 0 ? 1.0f / e.scale.y : 0,
             e.scale.z != 0 ? 1.0f / e.scale.z : 0);
    Mat4 normalMat = rot * Mat4::scale(inv);

    const Material& m = material(materials, e.material);
    pbr_.set("uModel", model);
    pbr_.setMat3("uNormalMat", normalMat);
    pbr_.set("uObjectScale", e.scale);
    pbr_.set("uBaseColor", m.baseColor);
    pbr_.set("uSecondColor", m.secondColor);
    pbr_.set("uEmissive", m.emissive);
    pbr_.set("uTint", e.tint);
    pbr_.set("uMetallic", m.metallic);
    pbr_.set("uRoughness", m.roughness);
    pbr_.set("uPatternScale", m.patternScale);
    pbr_.set("uWear", m.wear);
    pbr_.set("uPattern", static_cast<int>(m.pattern));
    pbr_.set("uUnlit", e.unlit ? 1 : 0);
    pbr_.set("uAlpha", e.alpha);
    glUniform4f(glGetUniformLocation(pbr_.id(), "uUVRect"), e.uvRect[0], e.uvRect[1], e.uvRect[2], e.uvRect[3]);
    const Texture* tex = texture(e.texture);
    pbr_.set("uHasTexture", tex ? 1 : 0);
    if (tex) tex->bind(0);
    mesh->draw();
    stats_.drawCalls++;
    stats_.triangles += mesh->indexCount() / 3;
}

void Renderer::render(const Scene& scene, const MaterialLibrary& materials) {
    stats_ = {};
    glViewport(0, 0, width_, height_);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const Camera& cam = scene.camera;
    const Environment& env = scene.environment;
    const Light& light = scene.light;
    float aspect = static_cast<float>(width_) / static_cast<float>(height_);
    Mat4 proj;
    if (cam.orthographic) {
        float hh = cam.orthoHeight * 0.5f, hw = hh * aspect;
        proj = Mat4::orthographic(-hw, hw, -hh, hh, cam.zNear, cam.zFar);
    } else {
        proj = Mat4::perspective(cam.fovDegrees * kPi / 180.0f, aspect, cam.zNear, cam.zFar);
    }
    Mat4 view = Mat4::lookAt(cam.position, cam.target, Vec3(0, 1, 0));
    Mat4 viewProj = proj * view;
    viewProj_ = viewProj;
    camRight_ = Vec3(view.at(0, 0), view.at(0, 1), view.at(0, 2));
    camUp_ = Vec3(view.at(1, 0), view.at(1, 1), view.at(1, 2));
    Vec3 toLight = normalize(-light.direction);
    Vec3 lightColor = light.color * light.intensity;

    // Cielo
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    sky_.use();
    sky_.set("uInvViewProj", viewProj.inverse());
    sky_.set("uCameraPos", cam.position);
    sky_.set("uSkyTop", env.skyTop);
    sky_.set("uSkyHorizon", env.skyHorizon);
    sky_.set("uGround", env.ground);
    sky_.set("uLightDir", toLight);
    sky_.set("uLightColor", light.color);
    sky_.set("uExposure", env.exposure);
    sky_.set("uSolid", env.solidBackground ? 1 : 0);
    sky_.set("uBackground", env.background);
    glBindVertexArray(skyVao_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);

    // Objetos
    pbr_.use();
    pbr_.set("uViewProj", viewProj);
    pbr_.set("uCameraPos", cam.position);
    pbr_.set("uLightDir", toLight);
    pbr_.set("uLightColor", lightColor);
    pbr_.set("uSkyTop", env.skyTop);
    pbr_.set("uSkyHorizon", env.skyHorizon);
    pbr_.set("uGround", env.ground);
    pbr_.set("uAmbient", env.ambient);
    pbr_.set("uFogDensity", env.fogDensity);
    pbr_.set("uExposure", env.exposure);

    pbr_.set("uTexture", 0);

    // 1) Objetos opacos.
    std::vector<const Entity*> transparent;
    for (const Entity& e : scene.entities()) {
        if (!e.alive || !e.visible || e.alpha <= 0.0f) continue;
        const Texture* tex = texture(e.texture);
        if (e.alpha < 1.0f || (tex && tex->hasAlpha())) {
            transparent.push_back(&e);
            continue;
        }
        drawEntity(e, materials);
    }

    // 2) Transparentes (sprites, cristal...): de atras hacia delante.
    if (!transparent.empty()) {
        Vec3 camPos = cam.position;
        std::sort(transparent.begin(), transparent.end(), [&](const Entity* a, const Entity* b) {
            Vec3 da = a->position - camPos, db = b->position - camPos;
            return dot(da, da) > dot(db, db);
        });
        glEnable(GL_BLEND);
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        for (const Entity* e : transparent) drawEntity(*e, materials);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
    glBindVertexArray(0);
}

std::vector<uint8_t> Renderer::readPixels() const {
    std::vector<uint8_t> px(static_cast<size_t>(width_) * height_ * 4);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width_, height_, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    return px;
}

}  // namespace nioro
