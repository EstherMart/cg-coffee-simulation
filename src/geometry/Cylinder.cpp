#include "geometry/Cylinder.h"

#include <cmath>

#include "geometry/Axis.h"
#include "geometry/Quadratic.h"
#include "geometry/Similarity.h"

Cylinder::Cylinder(const Vec3& baseCenter, const Vec3& axis, double radius, double height)
    : base_(baseCenter), axis_(unitAxis(axis)), radius_(radius), height_(height) {}

bool Cylinder::intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const {
    // s e a posicao ao longo do eixo: s = dot(p, axis_).
    const double sBottom = dot(base_, axis_);
    const double sTop = sBottom + height_;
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

    // Superficie lateral: distancia ao eixo igual a r, limitada em s.
    double roots[2];
    const int count = solveQuadratic(dot(dPerp, dPerp), 2 * dot(oPerp, dPerp),
                                     dot(oPerp, oPerp) - radius_ * radius_, roots);
    for (int i = 0; i < count; ++i) {
        const Vec3 p = ray.at(roots[i]);
        const double s = dot(p, axis_);
        const Vec3 q = perpendicular(p - base_, axis_);
        if (s >= sBottom && s <= sTop && offer(roots[i], q / radius_)) {
            // UV lateral (rotulo de lata): u pelo angulo em volta do eixo, 0 no lado +X
            // e crescendo pela regra da mao direita (ver axisFrame); v pela altura,
            // 0 na tampa inferior e 1 na superior.
            hit.u = angleU(q, axisFrame(axis_));
            hit.v = (s - sBottom) / height_;
        }
    }

    // Tampas: discos nos planos s = sBottom e s = sTop.
    if (std::abs(dA) > 1e-12) {
        const double planes[2] = {sBottom, sTop};
        const Vec3 centers[2] = {base_, base_ + axis_ * height_};
        const Vec3 normals[2] = {-axis_, axis_};
        const double sOrigin = dot(ray.origin, axis_);
        for (int i = 0; i < 2; ++i) {
            const double t = (planes[i] - sOrigin) / dA;
            const Vec3 q = perpendicular(ray.at(t) - centers[i], axis_);
            // UV das tampas: planar no disco, sem espelhar visto de fora (ver diskUv).
            if (dot(q, q) <= radius_ * radius_ && offer(t, normals[i])) {
                diskUv(q, axisFrame(axis_), radius_, i == 1, hit);
            }
        }
    }
    return found;
}

void Cylinder::transform(const Mat4& m) {
    const double s = similarityScale(m);
    base_ = m.applyToPoint(base_);
    // O eixo e um vetor: so a parte linear. Com espelho ele pode inverter, e a forma acompanha.
    axis_ = normalize(m.applyToVector(axis_));
    radius_ *= s;
    height_ *= s;
}

AABB Cylinder::bounds() const {
    // Uniao das caixas das duas tampas.
    AABB box = diskBounds(base_, axis_, radius_);
    const AABB top = diskBounds(base_ + axis_ * height_, axis_, radius_);
    box.expand(top.min);
    box.expand(top.max);
    return box;
}
