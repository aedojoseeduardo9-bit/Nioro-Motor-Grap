// Pruebas basicas del motor que no necesitan GPU.
#include <cmath>
#include <cstdio>
#include <set>
#include <string>

#include <cstring>

#include "png_samples.h"
#include "nioro/audio/Audio.h"
#include "nioro/core/Inflate.h"
#include "nioro/core/Math.h"
#include "nioro/physics/Physics.h"
#include "nioro/render/Font.h"
#include "nioro/render/Image.h"
#include "nioro/material/MaterialLibrary.h"
#include "nioro/scene/Scene.h"

static int failures = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::fprintf(stderr, "FALLO %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

using namespace nioro;

static void testMaterials() {
    MaterialLibrary lib;
    CHECK(lib.count() == 64000);
    CHECK(lib.count() >= 50000);

    // encode/decode ida y vuelta
    for (uint32_t id = 0; id < lib.count(); id += 997) CHECK(MaterialLibrary::encode(MaterialLibrary::decode(id)) == id);

    // nombres unicos
    std::set<std::string> names;
    for (uint32_t id = 0; id < lib.count(); ++id) names.insert(lib.name(id));
    CHECK(names.size() == lib.count());

    // busquedas
    auto oro = lib.find("oro");
    CHECK(oro.has_value());
    if (oro) CHECK(lib.name(*oro) == "Metal/Oro/Medio/Natural/Normal/Nuevo");

    auto marmol = lib.find("marmol carrara pulido");
    CHECK(marmol.has_value());
    if (marmol) CHECK(lib.name(*marmol).rfind("Mármol/Carrara/Medio/Pulido", 0) == 0);

    auto nogal = lib.find("Madera/Nogal/Muy Oscuro/Mate/Grande/Antiguo");
    CHECK(nogal.has_value());
    if (nogal) CHECK(lib.name(*nogal) == "Madera/Nogal/Muy Oscuro/Mate/Grande/Antiguo");

    auto cepillado = lib.find("metal cepillado cobre");
    CHECK(cepillado.has_value());
    if (cepillado) CHECK(lib.name(*cepillado).rfind("Metal Cepillado/Cobre", 0) == 0);

    CHECK(!lib.find("zzzz").has_value());
    CHECK(lib.find("123").value_or(0) == 123);

    // valores fisicos validos
    for (uint32_t id = 0; id < lib.count(); id += 13) {
        Material m = lib.get(id);
        CHECK(m.roughness >= 0.0f && m.roughness <= 1.0f);
        CHECK(m.metallic >= 0.0f && m.metallic <= 1.0f);
        CHECK(m.baseColor.x >= 0.0f && m.baseColor.x <= 1.0f);
    }

    CHECK(lib.search("madera nogal", 1000).size() == 5 * 5 * 4 * 4);
}

static void testMath() {
    Mat4 m = Mat4::translation({1, 2, 3}) * Mat4::rotationEuler({0.3f, 0.5f, 0.1f}) * Mat4::scale({2, 2, 2});
    Mat4 i = m * m.inverse();
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c) CHECK(std::fabs(i.at(r, c) - (r == c ? 1.0f : 0.0f)) < 1e-4f);
}

static void testScene() {
    Scene s;
    int a = s.create(MeshType::Cube);
    int b = s.create(MeshType::Sphere);
    CHECK(s.aliveCount() == 2);
    s.destroy(a);
    CHECK(s.get(a) == nullptr);
    CHECK(s.aliveCount() == 1);
    int c = s.create(MeshType::Torus);
    CHECK(c == a);  // reutiliza el hueco
    CHECK(s.get(b)->mesh == MeshType::Sphere);
    MeshType t;
    CHECK(meshTypeFromName("Esfera", t) && t == MeshType::Sphere);
    CHECK(!meshTypeFromName("triangulo", t));
}

static void testPng() {
    for (const PngSample& smp : pngSamples()) {
        Image img;
        std::string err;
        bool ok = decodePng(smp.data.data(), smp.data.size(), img, &err);
        if (!ok) std::fprintf(stderr, "PNG %s: %s\n", smp.name, err.c_str());
        CHECK(ok);
        if (!ok) continue;
        CHECK(img.width == smp.w && img.height == smp.h);
        int bad = 0;
        for (size_t i = 0; i < smp.rgba.size() && i < img.rgba.size(); ++i)
            if (std::abs(int(img.rgba[i]) - int(smp.rgba[i])) > 1) ++bad;
        if (bad) std::fprintf(stderr, "PNG %s: %d valores distintos\n", smp.name, bad);
        CHECK(bad == 0);
    }
    // Ida y vuelta con nuestro propio escritor.
    std::vector<uint8_t> px(7 * 5 * 4);
    for (size_t i = 0; i < px.size(); ++i) px[i] = static_cast<uint8_t>(i * 7);
    CHECK(writePng("/tmp/nioro_test.png", 7, 5, px, false));
    std::FILE* f = std::fopen("/tmp/nioro_test.png", "rb");
    std::vector<uint8_t> data(1 << 16);
    size_t n = f ? std::fread(data.data(), 1, data.size(), f) : 0;
    if (f) std::fclose(f);
    Image img;
    CHECK(decodePng(data.data(), n, img));
    CHECK(img.rgba == px);
}

static void testFont() {
    const PixelFont& font = PixelFont::instance();
    // 'á' = 'a' sin cambios + tilde encima.
    const auto& a = font.glyph('a');
    const auto& aa = font.glyph(0xE1);
    CHECK(aa.rows[PixelFont::kCapTop] != 0);
    CHECK(aa.rows[PixelFont::kCapTop + 4] == a.rows[PixelFont::kCapTop + 4]);
    CHECK(font.glyph(0xD1).rows[0] != 0);  // Ñ con tilde arriba
    CHECK(font.glyph(0xBF).rows[PixelFont::kCapTop] != 0);  // ¿
    CHECK(font.advanceWidth("Hola") == 4 * PixelFont::kAdvance - 1);
    int pixels = 0;
    font.forEachPixel("¡Año!", [&](int, int) { ++pixels; });
    CHECK(pixels > 20);
}

static void testAudio() {
    for (const auto& name : sfxPresetNames()) {
        SfxParams p;
        CHECK(sfxPreset(name, p));
        auto s = synthesize(p);
        float peak = 0;
        for (float v : s) peak = std::max(peak, std::fabs(v));
        CHECK(!s.empty() && peak > 0.05f && peak <= 1.0f);
    }
    auto song = renderMusic({{"C4 E4 G4 C5:2 . G4", 0, 0.3f}, {"C3:4 G2:4", 4, 0.3f}}, 120, 2);
    CHECK(song.size() == static_cast<size_t>(8 * 0.25 * kSampleRate));
    // WAV ida y vuelta.
    std::vector<float> tone(4410);
    for (size_t i = 0; i < tone.size(); ++i) tone[i] = 0.5f * std::sin(i * 0.1f);
    CHECK(writeWav("/tmp/nioro_test.wav", tone));
    std::FILE* f = std::fopen("/tmp/nioro_test.wav", "rb");
    std::vector<uint8_t> data(1 << 16);
    size_t n = f ? std::fread(data.data(), 1, data.size(), f) : 0;
    if (f) std::fclose(f);
    std::vector<float> back;
    CHECK(decodeWav(data.data(), n, back));
    CHECK(back.size() == tone.size());
    if (back.size() == tone.size()) CHECK(std::fabs(back[100] - tone[100]) < 0.001f);
    // Mezclador sin salida de sonido.
    AudioEngine eng;
    int snd = eng.addSound(tone);
    eng.play(snd, 1.0f);
    std::vector<float> buf(256 * 2);
    eng.mix(buf.data(), 256);
    float sum = 0;
    for (float v : buf) sum += std::fabs(v);
    CHECK(sum > 1.0f);
}

static void testPhysics() {
    Scene s;
    int ground = s.create(MeshType::Cube);
    s.get(ground)->scale = Vec3(10, 1, 10);
    s.get(ground)->position = Vec3(0, -0.5f, 0);
    int ball = s.create(MeshType::Sphere);
    s.get(ball)->position = Vec3(0, 3, 0);
    PhysicsWorld w;
    BodyDesc st;
    st.mass = 0;
    w.add(ground, st);
    int b = w.add(ball, BodyDesc{});
    bool touched = false;
    for (int i = 0; i < 180; ++i) {
        w.step(1.0f / 60.0f, s);
        if (!w.contacts().empty()) touched = true;
    }
    CHECK(touched);
    CHECK(w.body(b)->onGround);
    CHECK(std::fabs(s.get(ball)->position.y - 0.5f) < 0.05f);  // apoyada encima
    float d;
    CHECK(w.raycast(s, Vec3(0, 10, 0), Vec3(0, -1, 0), 50, d) == ball);
}

int main() {
    testMaterials();
    testMath();
    testScene();
    testPng();
    testFont();
    testAudio();
    testPhysics();
    if (failures) {
        std::fprintf(stderr, "%d prueba(s) fallaron\n", failures);
        return 1;
    }
    std::puts("Todas las pruebas pasaron");
    return 0;
}
