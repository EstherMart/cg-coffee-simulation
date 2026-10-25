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

// Referencial em volta do eixo unitario a, usado no UV das formas de revolucao:
// r marca u = 0 (componente de +X perpendicular ao eixo; +Z se o eixo for quase
// paralelo a X) e b = cross(a, r) marca u = 0.25. Com eixo Y: r = +X, b = -Z.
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

// u em [0, 1) pelo angulo de q (relativo ao eixo) em volta do eixo, pela regra
// da mao direita: 0 em r, 0.25 em b.
inline double angleU(const Vec3& q, const AxisFrame& frame) {
    constexpr double kTwoPi = 6.283185307179586;
    double u = std::atan2(dot(q, frame.b), dot(q, frame.r)) / kTwoPi;
    if (u < 0) u += 1;
    if (u >= 1) u -= 1;  // -0 arredondado
    return u;
}

// UV planar num disco (tampa ou base) de raio `radius`, com q relativo ao centro:
// u, v = posicao no disco levada para [0, 1]. Orientado para nao espelhar visto de
// fora: u cresce para r e v para b no disco voltado para +eixo, e para -b no voltado
// para -eixo. Com eixo Y: topo visto de cima tem u para +X e v para -Z; base vista
// de baixo tem u para +X e v para +Z.
inline void diskUv(const Vec3& q, const AxisFrame& frame, double radius, bool facesAxis,
                   HitRecord& hit) {
    const double side = facesAxis ? 1.0 : -1.0;
    hit.u = 0.5 + dot(q, frame.r) / (2 * radius);
    hit.v = 0.5 + side * dot(q, frame.b) / (2 * radius);
}
