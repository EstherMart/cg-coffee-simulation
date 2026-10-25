#pragma once
#include <cmath>

#include "math/Vec3.h"

// Caixa alinhada aos eixos, de `min` ate `max` (inclusive).
struct AABB {
    Vec3 min;
    Vec3 max;

    // Aumenta a caixa para conter o ponto p.
    void expand(const Vec3& p) {
        min = {std::fmin(min.x, p.x), std::fmin(min.y, p.y), std::fmin(min.z, p.z)};
        max = {std::fmax(max.x, p.x), std::fmax(max.y, p.y), std::fmax(max.z, p.z)};
    }
};
