#pragma once
#include <algorithm>
#include <cmath>

#include "geometry/Ray.h"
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

    // Teste de "slabs": verdadeiro se o raio cruza a caixa em algum t de [tMin, tMax].
    // Usado so para descartar objetos cedo, entao nunca pode dar falso negativo:
    // a caixa ganha uma folga minima, senao quadrilateros planos (espessura zero,
    // como piso e paredes) seriam perdidos.
    bool intersects(const Ray& ray, double tMin, double tMax) const {
        constexpr double kPadding = 1e-6;
        const double origin[3] = {ray.origin.x, ray.origin.y, ray.origin.z};
        const double dir[3] = {ray.direction.x, ray.direction.y, ray.direction.z};
        const double lo[3] = {min.x - kPadding, min.y - kPadding, min.z - kPadding};
        const double hi[3] = {max.x + kPadding, max.y + kPadding, max.z + kPadding};

        for (int i = 0; i < 3; ++i) {
            if (std::abs(dir[i]) < 1e-15) {
                // Raio paralelo a este par de planos: so passa se a origem estiver entre eles.
                if (origin[i] < lo[i] || origin[i] > hi[i]) return false;
                continue;
            }
            double t0 = (lo[i] - origin[i]) / dir[i];
            double t1 = (hi[i] - origin[i]) / dir[i];
            if (t0 > t1) std::swap(t0, t1);
            tMin = std::max(tMin, t0);
            tMax = std::min(tMax, t1);
            if (tMin > tMax) return false;
        }
        return true;
    }
};
