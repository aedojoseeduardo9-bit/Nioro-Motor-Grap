// Pruebas basicas del motor que no necesitan GPU.
#include <cmath>
#include <cstdio>
#include <set>
#include <string>

#include <algorithm>
#include <cstring>

#include "png_samples.h"
#include "nioro/android/ApkBuilder.h"
#include "nioro/audio/Audio.h"
#include "nioro/core/Crypto.h"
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

static std::string hex(const uint8_t* d, size_t n) {
    static const char* k = "0123456789abcdef";
    std::string s;
    for (size_t i = 0; i < n; ++i) { s += k[d[i] >> 4]; s += k[d[i] & 15]; }
    return s;
}

static void testCrypto() {
    auto h1 = Sha256::hash(reinterpret_cast<const uint8_t*>("abc"), 3);
    CHECK(hex(h1.data(), 32) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    auto h0 = Sha256::hash(nullptr, 0);
    CHECK(hex(h0.data(), 32) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    std::string m(1000000, 'a');
    Sha256 inc;
    for (size_t i = 0; i < m.size(); i += 777) inc.update(reinterpret_cast<const uint8_t*>(m.data()) + i, std::min<size_t>(777, m.size() - i));
    auto hm = inc.finish();
    CHECK(hex(hm.data(), 32) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
}

// Firma de prueba: debe coincidir byte a byte con "openssl dgst -sha256 -sign".
extern std::vector<uint8_t> nioroTestSign(const std::string& msg);

static std::vector<uint8_t> axmlDePrueba(bool utf8, const std::vector<std::string>& strs) {
    std::vector<uint8_t> pool;
    auto w16 = [](std::vector<uint8_t>& v, uint32_t x) { v.push_back(uint8_t(x)); v.push_back(uint8_t(x >> 8)); };
    auto w32 = [&](std::vector<uint8_t>& v, uint32_t x) { w16(v, x & 0xFFFF); w16(v, x >> 16); };
    std::vector<uint8_t> data;
    std::vector<uint32_t> offs;
    for (const auto& s : strs) {
        offs.push_back(static_cast<uint32_t>(data.size()));
        if (utf8) { data.push_back(uint8_t(s.size())); data.push_back(uint8_t(s.size())); data.insert(data.end(), s.begin(), s.end()); data.push_back(0); }
        else { w16(data, static_cast<uint32_t>(s.size())); for (char c : s) w16(data, uint8_t(c)); w16(data, 0); }
    }
    while (data.size() % 4) data.push_back(0);
    uint32_t hdr = 28, start = hdr + 4 * static_cast<uint32_t>(strs.size());
    w16(pool, 1); w16(pool, hdr); w32(pool, start + static_cast<uint32_t>(data.size()));
    w32(pool, static_cast<uint32_t>(strs.size())); w32(pool, 0); w32(pool, utf8 ? 0x100 : 0); w32(pool, start); w32(pool, 0);
    for (uint32_t o : offs) w32(pool, o);
    pool.insert(pool.end(), data.begin(), data.end());
    std::vector<uint8_t> resto = {0x80, 0x01, 0x08, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x01, 0x02, 0x03, 0x04};  // otro chunk
    std::vector<uint8_t> x;
    w16(x, 3); w16(x, 8); w32(x, static_cast<uint32_t>(8 + pool.size() + resto.size()));
    x.insert(x.end(), pool.begin(), pool.end());
    x.insert(x.end(), resto.begin(), resto.end());
    return x;
}

static void testApk() {
    auto sig = nioroTestSign("Nioro Motor Grap");
    CHECK(hex(sig.data(), sig.size()) == "0925d78af6fbf96544f06690050b4c76ade9a87275e19565ece74f185174d76f38f2441624787f01b1f8acba6d926b751e0236875a97fd6b67682fe07e31f7e34c213fe3272dfc3aa0599791b03392930c09f38bf46cc7e8f27c93318ce34515dee8665aaad0212e53296f2cec91547fe6f6797d971f3b2ad836de9eaf03414372b239c187c6d923d9becdfbbe3333fa02500c6a6437b188d0e8fa8be6adea035c3807b528628733dd56f8d38118e835a5472fdcf33691a4857dde00fa206f9d62fed483693d9aa24c0d963534d834b549c5d1bb76593edbe25fddc27a7ffb2c238bed474e9b02250eb43addc06a0b6bc2bb148102da7cd20847e3da9df6ed6a");
    CHECK(makeAppId("Mi Juego 2!") == "com.nioro.mijuego2");
    for (bool utf8 : {false, true}) {
        auto x = axmlDePrueba(utf8, {"package", kApkTemplateId, kApkTemplateLabel, std::string(kApkTemplateId) + ".PERMISO", "otro"});
        std::vector<uint8_t> a, b;
        CHECK(rewriteManifest(x, {{kApkTemplateId, "com.nioro.esquivaconnombrelargo"}, {kApkTemplateLabel, "Esquiva Ñandú"}}, true, a));
        CHECK(rewriteManifest(a, {{"com.nioro.esquivaconnombrelargo", kApkTemplateId}, {"Esquiva Ñandú", kApkTemplateLabel}}, true, b));
        CHECK(b == x);  // ida y vuelta exacta
        CHECK(a.size() > x.size());
        std::string sa(a.begin(), a.end());
        CHECK(sa.find(utf8 ? "com.nioro.esquivaconnombrelargo.PERMISO" : "c") != std::string::npos);
    }
}

int main() {
    testCrypto();
    testApk();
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
