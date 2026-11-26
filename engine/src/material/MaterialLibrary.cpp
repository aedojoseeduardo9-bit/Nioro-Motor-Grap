#include "nioro/material/MaterialLibrary.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <set>
#include <sstream>

namespace nioro {

namespace {

struct Tint {
    const char* name;
    uint32_t c1;  // color principal (sRGB hex)
    uint32_t c2;  // color secundario (sRGB hex)
};

using Palette = Tint[MaterialLibrary::kTints];

// ---------------------------------------------------------------------------
// Paletas de color
// ---------------------------------------------------------------------------
const Palette kMetals = {
    {"Oro", 0xFFD27A, 0xC9A04A},    {"Plata", 0xF2F2F0, 0xBDBDBD},
    {"Cobre", 0xF4A580, 0xB56A45},  {"Bronce", 0xD9A066, 0x8C6239},
    {"Hierro", 0xB0ADA8, 0x6E6C69}, {"Cromo", 0xF5F7FA, 0xC8CCD2},
    {"Titanio", 0xC9C3BA, 0x8E8980}, {"Latón", 0xE8CF8A, 0xA88E4E},
};
// En el oxido: c1 = oxido, c2 = metal que queda debajo.
const Palette kRust = {
    {"Hierro", 0x8B4A2B, 0xB0ADA8}, {"Cobre", 0x4FA38A, 0xF4A580},
    {"Acero", 0x9A5A35, 0xC0C0C0},  {"Bronce", 0x5E9C7A, 0xD9A066},
    {"Chapa", 0xA0522D, 0x9A9A92},  {"Ancla", 0x7A3B1E, 0x6E6C69},
    {"Tubería", 0xB8642E, 0x8A8A8A}, {"Valla", 0x6E3A22, 0xA8A8A0},
};
const Palette kWood = {
    {"Roble", 0xC49A6C, 0x8E6A43},  {"Pino", 0xE3C08D, 0xB8925A},
    {"Nogal", 0x7A5236, 0x4A3020},  {"Cerezo", 0xA85A3C, 0x6E3524},
    {"Ébano", 0x3A2A22, 0x1A1210},  {"Arce", 0xE8D2AE, 0xC2A57A},
    {"Caoba", 0x8A3E2A, 0x552318},  {"Bambú", 0xD8C27E, 0xA8924E},
};
const Palette kStone = {
    {"Granito", 0x9A9590, 0x4F4B48},   {"Basalto", 0x4A4A4C, 0x2A2A2C},
    {"Arenisca", 0xD2B48C, 0xA98A62},  {"Pizarra", 0x5A6068, 0x3A3E44},
    {"Caliza", 0xDCD6C4, 0xB5AE98},    {"Lava", 0x3A2522, 0xC24A1A},
    {"Obsidiana", 0x1E1C22, 0x3A3644}, {"Cuarzo", 0xEDE8EE, 0xC8BED0},
};
const Palette kMarble = {
    {"Carrara", 0xF2F2F0, 0x9EA2A8}, {"Marquina", 0x202022, 0xD8D8D8},
    {"Verde", 0x2F5E4A, 0xD6E6DA},   {"Rosa", 0xE8C4BE, 0xA8706A},
    {"Crema", 0xEFE3C8, 0xB8A07A},   {"Azul", 0x3A5A8A, 0xDCE4F0},
    {"Dorado", 0x2A2420, 0xD4AF37},  {"Gris", 0x9A9A9E, 0x505055},
};
// En los ladrillos: c1 = ladrillo, c2 = mortero.
const Palette kBrick = {
    {"Rojo", 0xA8442E, 0xD8D0C4},     {"Naranja", 0xC8683A, 0xD8D0C4},
    {"Amarillo", 0xD8B870, 0xC8C0B0}, {"Gris", 0x7A7A7A, 0x4A4A4A},
    {"Blanco", 0xE8E4DC, 0xB8B4AC},   {"Marrón", 0x7A4A32, 0xBFB6A8},
    {"Negro", 0x2E2B2A, 0x8A8580},    {"Antiguo", 0x8E5A44, 0x9A9284},
};
const Palette kTile = {
    {"Blanco", 0xF4F4F2, 0xB0B0B0},    {"Negro", 0x1E1E20, 0xF0F0F0},
    {"Azul", 0x2E5FA8, 0xE8EEF6},      {"Verde", 0x2F8A5A, 0xE6F2EA},
    {"Terracota", 0xC0643C, 0xA04C2C}, {"Gris", 0x8A8C90, 0x5A5C60},
    {"Crema", 0xECE0C4, 0xC4B494},     {"Rojo", 0xB82E2E, 0xF0E6E6},
};
const Palette kColors = {
    {"Rojo", 0xD62828, 0x8A1A1A},     {"Azul", 0x2860D6, 0x1A3A8A},
    {"Verde", 0x2EA84A, 0x1A6A2E},    {"Amarillo", 0xF2C81E, 0xB08A10},
    {"Blanco", 0xF2F2F2, 0xC8C8C8},   {"Negro", 0x202020, 0x404040},
    {"Naranja", 0xF07A1E, 0xA8500F},  {"Morado", 0x8A3AC8, 0x5A2486},
};
const Palette kEarth = {
    {"Tierra", 0x6E4C32, 0x4A3222},  {"Barro", 0x5A4030, 0x3A2A20},
    {"Arena", 0xDCC69A, 0xB8A272},   {"Arcilla", 0xB8704A, 0x8A4E32},
    {"Grava", 0x8A847A, 0x5A564E},   {"Turba", 0x3A2C22, 0x22180F},
    {"Ceniza", 0x7A7672, 0x4A4744},  {"Desierto", 0xE0B080, 0xB88A5A},
};
const Palette kPlant = {
    {"Césped", 0x4A8A2E, 0x2E5A1A}, {"Musgo", 0x5A6E2A, 0x3A4A1A},
    {"Hoja", 0x3A7A3A, 0x6EA040},   {"Seto", 0x2E5A2E, 0x1A3A1A},
    {"Otoño", 0xC8782A, 0x8A3A1A},  {"Seco", 0xA89A5A, 0x7A6E3A},
    {"Selva", 0x1E6A3A, 0x0F3A1E},  {"Lima", 0x8AC83A, 0x5A8A1E},
};
const Palette kIce = {
    {"Hielo", 0xCDE8F5, 0x9CC8E0},    {"Nieve", 0xF8FAFC, 0xD8E0E8},
    {"Glaciar", 0xA8D8EA, 0x6AA8C8},  {"Escarcha", 0xE8F0F4, 0xB8C8D0},
    {"Cristal", 0xD8F0F8, 0xA8D0E0},  {"Polar", 0xF0F6FA, 0xC8D8E4},
    {"Iceberg", 0xB8E0F0, 0x7AB8D8},  {"Granizo", 0xE0E8EC, 0xA8B8C0},
};
const Palette kLeather = {
    {"Marrón", 0x6A3E22, 0x4A2A16}, {"Negro", 0x221E1C, 0x3A3430},
    {"Coñac", 0x9A5A2A, 0x6A3A1A},  {"Rojo", 0x7A2222, 0x4A1414},
    {"Crema", 0xD8C4A0, 0xB0986E},  {"Gris", 0x6A6866, 0x4A4846},
    {"Verde", 0x3A4A2E, 0x22301A},  {"Azul", 0x2A3A5A, 0x1A2438},
};
const Palette kConcrete = {
    {"Gris", 0xA0A0A0, 0x707070},    {"Claro", 0xC8C6C2, 0x9A9894},
    {"Oscuro", 0x5A5A5C, 0x3A3A3C},  {"Cálido", 0xB0A898, 0x807868},
    {"Frío", 0x9AA0A8, 0x6A7078},    {"Liso", 0xBAB8B4, 0x8A8884},
    {"Tosco", 0x8A8680, 0x5A5650},   {"Pintado", 0xD8D4CC, 0xA8A49C},
};
const Palette kCarbon = {
    {"Negro", 0x1A1A1C, 0x3A3A3E}, {"Gris", 0x3A3A3E, 0x6A6A70},
    {"Azul", 0x1A2A4A, 0x3A5A9A},  {"Rojo", 0x3A1414, 0x8A2222},
    {"Verde", 0x142A1A, 0x2A6A3A}, {"Oro", 0x2A2214, 0x9A7A2A},
    {"Plata", 0x2A2A2E, 0xA0A0A8}, {"Morado", 0x2A1A3A, 0x6A3A8A},
};

// ---------------------------------------------------------------------------
// Familias
// ---------------------------------------------------------------------------
struct Family {
    const char* name;
    Pattern pattern;
    float metallic;
    float roughness;
    float patternScale;
    const Tint* palette;
    bool emissive;
};

const Family kFamilyTable[MaterialLibrary::kFamilies] = {
    {"Metal", Pattern::Solid, 1.0f, 0.22f, 1.0f, kMetals, false},
    {"Metal Cepillado", Pattern::Brushed, 1.0f, 0.38f, 1.0f, kMetals, false},
    {"Óxido", Pattern::Rust, 1.0f, 0.80f, 1.2f, kRust, false},
    {"Madera", Pattern::Wood, 0.0f, 0.55f, 1.0f, kWood, false},
    {"Tarima", Pattern::Bricks, 0.0f, 0.45f, 0.7f, kWood, false},
    {"Piedra", Pattern::Noise, 0.0f, 0.85f, 1.5f, kStone, false},
    {"Mármol", Pattern::Marble, 0.0f, 0.15f, 1.0f, kMarble, false},
    {"Ladrillo", Pattern::Bricks, 0.0f, 0.85f, 1.0f, kBrick, false},
    {"Baldosa", Pattern::Tiles, 0.0f, 0.20f, 1.0f, kTile, false},
    {"Tela", Pattern::Fabric, 0.0f, 0.90f, 1.0f, kColors, false},
    {"Plástico", Pattern::Solid, 0.0f, 0.35f, 1.0f, kColors, false},
    {"Goma", Pattern::Noise, 0.0f, 0.90f, 8.0f, kColors, false},
    {"Cerámica", Pattern::Solid, 0.0f, 0.10f, 1.0f, kColors, false},
    {"Suelo", Pattern::Noise, 0.0f, 0.95f, 1.0f, kEarth, false},
    {"Vegetación", Pattern::Noise, 0.0f, 0.80f, 2.0f, kPlant, false},
    {"Hielo", Pattern::Noise, 0.0f, 0.06f, 0.8f, kIce, false},
    {"Cuero", Pattern::Noise, 0.0f, 0.60f, 10.0f, kLeather, false},
    {"Hormigón", Pattern::Noise, 0.0f, 0.90f, 3.0f, kConcrete, false},
    {"Fibra de Carbono", Pattern::Twill, 0.3f, 0.30f, 1.0f, kCarbon, false},
    {"Neón", Pattern::Solid, 0.0f, 0.40f, 1.0f, kColors, true},
};

const char* kToneNames[MaterialLibrary::kTones] = {"Muy Claro", "Claro", "Medio", "Oscuro", "Muy Oscuro"};
const float kToneMul[MaterialLibrary::kTones] = {1.45f, 1.2f, 1.0f, 0.7f, 0.45f};

const char* kFinishNames[MaterialLibrary::kFinishes] = {"Pulido", "Satinado", "Natural", "Mate", "Rugoso"};
const float kFinishOffset[MaterialLibrary::kFinishes] = {-0.35f, -0.15f, 0.0f, 0.15f, 0.3f};

const char* kScaleNames[MaterialLibrary::kScales] = {"Fina", "Normal", "Grande", "Enorme"};
const float kScaleMul[MaterialLibrary::kScales] = {2.5f, 1.0f, 0.5f, 0.25f};

const char* kAgeNames[MaterialLibrary::kAges] = {"Nuevo", "Usado", "Viejo", "Antiguo"};
const float kAgeWear[MaterialLibrary::kAges] = {0.0f, 0.25f, 0.55f, 0.85f};

constexpr int kDefaultTone = 2;
constexpr int kDefaultFinish = 2;
constexpr int kDefaultScale = 1;
constexpr int kDefaultAge = 0;

float srgbToLinear(float c) {
    return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
}

Vec3 hexToLinear(uint32_t hex) {
    return {srgbToLinear(((hex >> 16) & 0xFF) / 255.0f), srgbToLinear(((hex >> 8) & 0xFF) / 255.0f),
            srgbToLinear((hex & 0xFF) / 255.0f)};
}

Vec3 applyTone(const Vec3& c, float mul) {
    Vec3 r = c * mul;
    // Al aclarar, mezcla hacia blanco para no saturar.
    if (mul > 1.0f) {
        float t = (mul - 1.0f) * 0.5f;
        r = Vec3(mixf(r.x, 1.0f, t), mixf(r.y, 1.0f, t), mixf(r.z, 1.0f, t));
    }
    return {clampf(r.x, 0, 1), clampf(r.y, 0, 1), clampf(r.z, 0, 1)};
}

// Pasa a minusculas y quita tildes (UTF-8) para comparar.
std::string normalize(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (c == 0xC3 && i + 1 < s.size()) {
            unsigned char d = static_cast<unsigned char>(s[++i]);
            switch (d) {
                case 0xA1: case 0x81: out += 'a'; break;
                case 0xA9: case 0x89: out += 'e'; break;
                case 0xAD: case 0x8D: out += 'i'; break;
                case 0xB3: case 0x93: out += 'o'; break;
                case 0xBA: case 0x9A: case 0xBC: case 0x9C: out += 'u'; break;
                case 0xB1: case 0x91: out += 'n'; break;
                default: break;
            }
            continue;
        }
        out += static_cast<char>(std::tolower(c));
    }
    return out;
}

std::vector<std::string> tokenize(const std::string& s) {
    std::vector<std::string> tokens;
    std::string cur;
    for (char ch : normalize(s)) {
        if (ch == '/' || ch == ' ' || ch == ',' || ch == '-' || ch == '_' || ch == '.') {
            if (!cur.empty()) tokens.push_back(cur);
            cur.clear();
        } else {
            cur += ch;
        }
    }
    if (!cur.empty()) tokens.push_back(cur);
    return tokens;
}

// Devuelve cuantas palabras (significativas) del nombre aparecen en los tokens,
// o 0 si alguna no aparece. Las palabras de 1-2 letras ("de") se ignoran.
int matchWords(const char* name, const std::set<std::string>& tokens, std::set<std::string>* used) {
    std::vector<std::string> words = tokenize(name);
    int matched = 0;
    for (const auto& w : words) {
        if (w.size() <= 2) continue;
        if (!tokens.count(w)) return 0;
        ++matched;
    }
    if (matched && used)
        for (const auto& w : words) used->insert(w);
    return matched;
}

// Elige el nombre que mas palabras coinciden. Devuelve -1 si ninguno.
int bestMatch(const char* const* names, int n, const std::set<std::string>& tokens, std::set<std::string>* used) {
    int best = -1, bestScore = 0;
    for (int i = 0; i < n; ++i) {
        int score = matchWords(names[i], tokens, nullptr);
        if (score > bestScore) { best = i; bestScore = score; }
    }
    if (best >= 0) matchWords(names[best], tokens, used);
    return best;
}

}  // namespace

MaterialLibrary::MaterialLibrary() = default;

uint32_t MaterialLibrary::count() const {
    return static_cast<uint32_t>(kFamilies * kTints * kTones * kFinishes * kScales * kAges);
}

uint32_t MaterialLibrary::encode(const Index& i) {
    uint32_t id = static_cast<uint32_t>(i.family);
    id = id * kTints + i.tint;
    id = id * kTones + i.tone;
    id = id * kFinishes + i.finish;
    id = id * kScales + i.scale;
    id = id * kAges + i.age;
    return id;
}

MaterialLibrary::Index MaterialLibrary::decode(uint32_t id) {
    Index i{};
    i.age = id % kAges; id /= kAges;
    i.scale = id % kScales; id /= kScales;
    i.finish = id % kFinishes; id /= kFinishes;
    i.tone = id % kTones; id /= kTones;
    i.tint = id % kTints; id /= kTints;
    i.family = static_cast<int>(id % kFamilies);
    return i;
}

std::string MaterialLibrary::name(uint32_t id) const {
    if (id >= count()) id = 0;
    Index i = decode(id);
    const Family& f = kFamilyTable[i.family];
    std::string n = f.name;
    n += '/'; n += f.palette[i.tint].name;
    n += '/'; n += kToneNames[i.tone];
    n += '/'; n += kFinishNames[i.finish];
    n += '/'; n += kScaleNames[i.scale];
    n += '/'; n += kAgeNames[i.age];
    return n;
}

Material MaterialLibrary::get(uint32_t id) const {
    if (id >= count()) id = 0;
    Index i = decode(id);
    const Family& f = kFamilyTable[i.family];
    const Tint& t = f.palette[i.tint];

    Material m;
    m.name = name(id);
    m.pattern = f.pattern;
    m.metallic = f.metallic;
    m.baseColor = applyTone(hexToLinear(t.c1), kToneMul[i.tone]);
    m.secondColor = applyTone(hexToLinear(t.c2), kToneMul[i.tone]);
    m.roughness = clampf(f.roughness + kFinishOffset[i.finish], 0.03f, 1.0f);
    m.patternScale = f.patternScale * kScaleMul[i.scale];
    m.wear = kAgeWear[i.age];
    if (f.emissive) {
        m.emissive = m.baseColor * 1.6f;
        m.wear *= 0.3f;
    }
    return m;
}

std::optional<uint32_t> MaterialLibrary::find(const std::string& query) const {
    std::vector<std::string> list = tokenize(query);
    if (list.empty()) return std::nullopt;

    // Un numero se interpreta como id directo.
    if (std::all_of(list[0].begin(), list[0].end(), ::isdigit) && list.size() == 1) {
        uint32_t id = static_cast<uint32_t>(std::stoul(list[0]));
        if (id < count()) return id;
        return std::nullopt;
    }

    std::set<std::string> tokens(list.begin(), list.end());
    std::set<std::string> used;

    const char* familyNames[kFamilies];
    for (int i = 0; i < kFamilies; ++i) familyNames[i] = kFamilyTable[i].name;
    int family = bestMatch(familyNames, kFamilies, tokens, &used);

    int tint = -1;
    auto tintsOf = [](int fam, const char** out) {
        for (int i = 0; i < kTints; ++i) out[i] = kFamilyTable[fam].palette[i].name;
    };
    const char* tintNamesArr[kTints];
    if (family >= 0) {
        tintsOf(family, tintNamesArr);
        tint = bestMatch(tintNamesArr, kTints, tokens, &used);
    } else {
        // Sin familia: la primera familia que tenga ese tinte.
        for (int f = 0; f < kFamilies && tint < 0; ++f) {
            tintsOf(f, tintNamesArr);
            tint = bestMatch(tintNamesArr, kTints, tokens, &used);
            if (tint >= 0) family = f;
        }
    }

    int tone = bestMatch(kToneNames, kTones, tokens, &used);
    int finish = bestMatch(kFinishNames, kFinishes, tokens, &used);
    int scale = bestMatch(kScaleNames, kScales, tokens, &used);
    int age = bestMatch(kAgeNames, kAges, tokens, &used);

    if (family < 0 && tint < 0 && tone < 0 && finish < 0 && scale < 0 && age < 0) return std::nullopt;

    Index idx{};
    idx.family = family < 0 ? 0 : family;
    idx.tint = tint < 0 ? 0 : tint;
    idx.tone = tone < 0 ? kDefaultTone : tone;
    idx.finish = finish < 0 ? kDefaultFinish : finish;
    idx.scale = scale < 0 ? kDefaultScale : scale;
    idx.age = age < 0 ? kDefaultAge : age;
    return encode(idx);
}

std::vector<uint32_t> MaterialLibrary::search(const std::string& query, size_t limit) const {
    std::vector<std::string> tokens = tokenize(query);
    std::vector<uint32_t> result;
    const uint32_t n = count();
    for (uint32_t id = 0; id < n && result.size() < limit; ++id) {
        std::string nm = normalize(name(id));
        bool ok = true;
        for (const auto& t : tokens)
            if (nm.find(t) == std::string::npos) { ok = false; break; }
        if (ok) result.push_back(id);
    }
    return result;
}

std::vector<std::string> MaterialLibrary::familyNames() const {
    std::vector<std::string> r;
    for (const auto& f : kFamilyTable) r.emplace_back(f.name);
    return r;
}

std::vector<std::string> MaterialLibrary::tintNames(int family) const {
    std::vector<std::string> r;
    if (family < 0 || family >= kFamilies) return r;
    for (int i = 0; i < kTints; ++i) r.emplace_back(kFamilyTable[family].palette[i].name);
    return r;
}

const char* MaterialLibrary::toneName(int i) { return kToneNames[i]; }
const char* MaterialLibrary::finishName(int i) { return kFinishNames[i]; }
const char* MaterialLibrary::scaleName(int i) { return kScaleNames[i]; }
const char* MaterialLibrary::ageName(int i) { return kAgeNames[i]; }

}  // namespace nioro
