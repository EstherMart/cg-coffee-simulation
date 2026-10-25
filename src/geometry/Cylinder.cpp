#include "geometry/Cylinder.h"

#include <cmath>

#include "geometry/Quadratic.h"

bool Cylinder::intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const {
    const double yBottom = base_.y;
    const double yTop = base_.y + height_;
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

    // Superficie lateral: x^2 + z^2 = r^2, limitada em y.
    double roots[2];
    const int count = solveQuadratic(d.x * d.x + d.z * d.z, 2 * (o.x * d.x + o.z * d.z),
                                     o.x * o.x + o.z * o.z - radius_ * radius_, roots);
    for (int i = 0; i < count; ++i) {
        const Vec3 p = ray.at(roots[i]);
        if (p.y >= yBottom && p.y <= yTop) {
            offer(roots[i], Vec3(p.x - base_.x, 0, p.z - base_.z) / radius_);
        }
    }

    // Tampas: discos nos planos y = yBottom e y = yTop.
    if (std::abs(d.y) > 1e-12) {
        const double planes[2] = {yBottom, yTop};
        const Vec3 normals[2] = {Vec3(0, -1, 0), Vec3(0, 1, 0)};
        for (int i = 0; i < 2; ++i) {
            const double t = (planes[i] - ray.origin.y) / d.y;
            const Vec3 p = ray.at(t);
            const double dx = p.x - base_.x, dz = p.z - base_.z;
            if (dx * dx + dz * dz <= radius_ * radius_) offer(t, normals[i]);
        }
    }
    return found;
}

AABB Cylinder::bounds() const {
    return {{base_.x - radius_, base_.y, base_.z - radius_},
            {base_.x + radius_, base_.y + height_, base_.z + radius_}};
}
