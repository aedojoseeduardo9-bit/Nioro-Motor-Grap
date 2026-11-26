// Nioro Motor Grap - Biblioteca de materiales.
//
// La biblioteca contiene 64.000 materiales generados de forma determinista:
//   20 familias x 8 tintes x 5 tonos x 5 acabados x 4 escalas x 4 edades
// Cada material tiene un id (0..count-1) y un nombre como
//   "Madera/Roble/Medio/Satinado/Normal/Nuevo"
// No se guardan en disco: se calculan al pedirlos, asi que ocupan 0 bytes.
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "nioro/material/Material.h"

namespace nioro {

class MaterialLibrary {
public:
    static constexpr int kFamilies = 20;
    static constexpr int kTints = 8;
    static constexpr int kTones = 5;
    static constexpr int kFinishes = 5;
    static constexpr int kScales = 4;
    static constexpr int kAges = 4;

    MaterialLibrary();

    // Numero total de materiales (64.000).
    uint32_t count() const;

    // Material por id. Si el id no existe devuelve el material 0.
    Material get(uint32_t id) const;

    // Nombre completo del material.
    std::string name(uint32_t id) const;

    // Busca por nombre parcial, p.ej. "oro", "Madera/Nogal/Oscuro",
    // "marmol carrara pulido". Las partes que falten usan valores por defecto.
    // No distingue mayusculas ni tildes.
    std::optional<uint32_t> find(const std::string& query) const;

    // Ids de todos los materiales que contienen todas las palabras de la busqueda.
    std::vector<uint32_t> search(const std::string& query, size_t limit = 100) const;

    // Nombres de cada dimension (para catalogos y el futuro editor).
    std::vector<std::string> familyNames() const;
    std::vector<std::string> tintNames(int family) const;
    static const char* toneName(int i);
    static const char* finishName(int i);
    static const char* scaleName(int i);
    static const char* ageName(int i);

    struct Index { int family, tint, tone, finish, scale, age; };
    static uint32_t encode(const Index& idx);
    static Index decode(uint32_t id);
};

}  // namespace nioro
