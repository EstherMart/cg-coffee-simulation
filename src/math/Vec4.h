#pragma once
#include "math/Vec3.h"

// Vetor 4D em coordenadas homogeneas: ponto tem w = 1, vetor (direcao) tem w = 0.
struct Vec4 {
    double x = 0, y = 0, z = 0, w = 0;

    Vec4() = default;
    Vec4(double x, double y, double z, double w) : x(x), y(y), z(z), w(w) {}

    static Vec4 point(const Vec3& p) { return {p.x, p.y, p.z, 1.0}; }
    static Vec4 vector(const Vec3& v) { return {v.x, v.y, v.z, 0.0}; }

    // Descarta w (sem divisao: as transformacoes do projeto sao afins).
    Vec3 xyz() const { return {x, y, z}; }
};
