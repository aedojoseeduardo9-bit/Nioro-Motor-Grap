// Pruebas basicas del motor que no necesitan GPU.
#include <cmath>
#include <cstdio>
#include <set>
#include <string>

#include "nioro/core/Math.h"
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

int main() {
    testMaterials();
    testMath();
    testScene();
    if (failures) {
        std::fprintf(stderr, "%d prueba(s) fallaron\n", failures);
        return 1;
    }
    std::puts("Todas las pruebas pasaron");
    return 0;
}
