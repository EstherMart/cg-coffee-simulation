#pragma once
#include <cmath>
#include <stdexcept>

#include "geometry/AABB.h"

// Auxiliares das formas com eixo (cilindro e cone).

// Eixo normalizado. Lanca std::invalid_argument se for nulo.
inline Vec3 unitAxis(const Vec3& axis) {
    const double len = length(axis);
    if (!(len > 1e-12)) throw std::invalid_argument("eixo nulo");
    return axis / len;
}

// Componente de v perpendicular ao eixo unitario a.
inline Vec3 perpendicular(const Vec3& v, const Vec3& a) { return v - a * dot(v, a); }

// Caixa de um disco de centro c, normal unitaria a e raio r: na coordenada i
// o disco se estende r * sqrt(1 - a_i^2) para cada lado.
inline AABB diskBounds(const Vec3& c, const Vec3& a, double r) {
    const Vec3 e(r * std::sqrt(std::fmax(0.0, 1 - a.x * a.x)),
                 r * std::sqrt(std::fmax(0.0, 1 - a.y * a.y)),
                 r * std::sqrt(std::fmax(0.0, 1 - a.z * a.z)));
    return {c - e, c + e};
}
