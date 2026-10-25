#include "geometry/Cone.h"

#include <cmath>

#include "geometry/Quadratic.h"

bool Cone::intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const {
    const double yApex = base_.y + height_;
    const Vec3 o = ray.origin - base_;
    const Vec3& d = ray.direction;

    bool found = false;
    double limit = tMax;
    auto offer = [&](double t, const Vec3& normal) {
        if (hit.accept(ray, t, normal, tMin, limit)) {
            limit = t;
            found = true;
        }
    };

    // Superficie lateral: x^2 + z^2 = k^2 (yApex - y)^2, com k = raio/altura.
    const double k2 = (radius_ / height_) * (radius_ / height_);
    const double oy = yApex - ray.origin.y;  // distancia vertical da origem ao apice
    double roots[2];
    const int count = solveQuadratic(d.x * d.x + d.z * d.z - k2 * d.y * d.y,
                                     2 * (o.x * d.x + o.z * d.z + k2 * oy * d.y),
                                     o.x * o.x + o.z * o.z - k2 * oy * oy, roots);
    for (int i = 0; i < count; ++i) {
        const Vec3 p = ray.at(roots[i]);
        if (p.y >= base_.y && p.y <= yApex) {
            // Gradiente da equacao implicita.
            offer(roots[i], normalize(Vec3(p.x - base_.x, k2 * (yApex - p.y), p.z - base_.z)));
        }
    }

    // Base: disco no plano y = base_.y.
    if (std::abs(d.y) > 1e-12) {
        const double t = (base_.y - ray.origin.y) / d.y;
        const Vec3 p = ray.at(t);
        const double dx = p.x - base_.x, dz = p.z - base_.z;
        if (dx * dx + dz * dz <= radius_ * radius_) offer(t, Vec3(0, -1, 0));
    }
    return found;
}

AABB Cone::bounds() const {
    // A base e a parte mais larga; o apice fica dentro dela em x e z.
    return {{base_.x - radius_, base_.y, base_.z - radius_},
            {base_.x + radius_, base_.y + height_, base_.z + radius_}};
}
