#include "geometry/Cone.h"

#include <cmath>

#include "geometry/Axis.h"
#include "geometry/Quadratic.h"
#include "geometry/Similarity.h"

Cone::Cone(const Vec3& baseCenter, const Vec3& axis, double radius, double height)
    : base_(baseCenter), axis_(unitAxis(axis)), radius_(radius), height_(height) {}

bool Cone::intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const {
    // s e a posicao ao longo do eixo: s = dot(p, axis_).
    const double sBase = dot(base_, axis_);
    const double sApex = sBase + height_;
    const Vec3& d = ray.direction;
    const double dA = dot(d, axis_);
    const Vec3 dPerp = perpendicular(d, axis_);
    const Vec3 oPerp = perpendicular(ray.origin - base_, axis_);

    bool found = false;
    double limit = tMax;
    // Retorna true se aceitou o ponto; quem chama preenche o UV.
    auto offer = [&](double t, const Vec3& normal) {
        if (!hit.accept(ray, t, normal, tMin, limit)) return false;
        limit = t;
        found = true;
        return true;
    };

    // Superficie lateral: (distancia ao eixo)^2 = k^2 (sApex - s)^2, com k = raio/altura.
    const double k2 = (radius_ / height_) * (radius_ / height_);
    const double oy = sApex - dot(ray.origin, axis_);  // da origem ao apice, ao longo do eixo
    double roots[2];
    const int count = solveQuadratic(dot(dPerp, dPerp) - k2 * dA * dA,
                                     2 * (dot(oPerp, dPerp) + k2 * oy * dA),
                                     dot(oPerp, oPerp) - k2 * oy * oy, roots);
    for (int i = 0; i < count; ++i) {
        const Vec3 p = ray.at(roots[i]);
        const double s = dot(p, axis_);
        const Vec3 q = perpendicular(p - base_, axis_);
        // Normal: gradiente da equacao implicita.
        const Vec3 normal = normalize(q + axis_ * (k2 * (sApex - s)));
        if (s >= sBase && s <= sApex && offer(roots[i], normal)) {
            // UV lateral: u pelo angulo em volta do eixo, 0 no lado +X e crescendo pela
            // regra da mao direita (ver axisFrame); v pela altura, 0 na base e 1 no apice.
            hit.u = angleU(q, axisFrame(axis_));
            hit.v = (s - sBase) / height_;
        }
    }

    // Base: disco no plano s = sBase.
    if (std::abs(dA) > 1e-12) {
        const double t = (sBase - dot(ray.origin, axis_)) / dA;
        const Vec3 q = perpendicular(ray.at(t) - base_, axis_);
        // UV da base: planar no disco, sem espelhar visto de fora (ver diskUv).
        if (dot(q, q) <= radius_ * radius_ && offer(t, -axis_)) {
            diskUv(q, axisFrame(axis_), radius_, false, hit);
        }
    }
    return found;
}

void Cone::transform(const Mat4& m) {
    const double s = similarityScale(m);
    base_ = m.applyToPoint(base_);
    // O eixo e um vetor: so a parte linear. Com espelho ele pode inverter, e a forma acompanha.
    axis_ = normalize(m.applyToVector(axis_));
    radius_ *= s;
    height_ *= s;
}

AABB Cone::bounds() const {
    // Caixa da base mais o apice.
    AABB box = diskBounds(base_, axis_, radius_);
    box.expand(base_ + axis_ * height_);
    return box;
}
