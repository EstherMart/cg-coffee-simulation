#include "geometry/Sphere.h"

#include "geometry/Quadratic.h"
#include "geometry/Similarity.h"

bool Sphere::intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const {
    const Vec3 oc = ray.origin - center_;
    double roots[2];
    const int count = solveQuadratic(1.0, 2 * dot(oc, ray.direction),
                                     dot(oc, oc) - radius_ * radius_, roots);
    for (int i = 0; i < count; ++i) {
        if (hit.accept(ray, roots[i], (ray.at(roots[i]) - center_) / radius_, tMin, tMax)) {
            return true;
        }
    }
    return false;
}

void Sphere::transform(const Mat4& m) {
    const double s = similarityScale(m);
    center_ = m.applyToPoint(center_);
    radius_ *= s;
}

AABB Sphere::bounds() const {
    const Vec3 r(radius_, radius_, radius_);
    return {center_ - r, center_ + r};
}
