#pragma once
#include <cmath>
#include <stdexcept>

#include "geometry/AABB.h"
#include "geometry/HitRecord.h"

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

// Referencial do UV em volta do eixo a: r marca u = 0 (lado +X) e b = cross(a, r).
struct AxisFrame {
    Vec3 r;
    Vec3 b;
};

inline AxisFrame axisFrame(const Vec3& a) {
    Vec3 r = perpendicular(Vec3(1, 0, 0), a);
    if (dot(r, r) < 1e-6) r = perpendicular(Vec3(0, 0, 1), a);
    r = normalize(r);
    return {r, cross(a, r)};
}

// u em [0, 1) pelo angulo de q em volta do eixo (regra da mao direita).
inline double angleU(const Vec3& q, const AxisFrame& frame) {
    constexpr double kTwoPi = 6.283185307179586;
    double u = std::atan2(dot(q, frame.b), dot(q, frame.r)) / kTwoPi;
    if (u < 0) u += 1;
    if (u >= 1) u -= 1;  // -0 arredondado
    return u;
}

// UV planar de um disco (tampa ou base), sem espelhar visto de fora.
inline void diskUv(const Vec3& q, const AxisFrame& frame, double radius, bool facesAxis,
                   HitRecord& hit) {
    const double side = facesAxis ? 1.0 : -1.0;
    hit.u = 0.5 + dot(q, frame.r) / (2 * radius);
    hit.v = 0.5 + side * dot(q, frame.b) / (2 * radius);
}
