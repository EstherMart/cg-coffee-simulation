#include "geometry/AffineShape.h"

#include <cmath>

bool AffineShape::intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const {
    const Vec3 direction = toLocal_.applyToVector(ray.direction);
    // As formas pedem direcao unitaria. Normalizar muda a unidade de t: tLocal = t * scale.
    const double scale = length(direction);
    const Ray local{toLocal_.applyToPoint(ray.origin), direction / scale};
    if (!shape_->intersect(local, tMin * scale, tMax * scale, hit)) return false;

    hit.t /= scale;
    hit.point = ray.at(hit.t);
    // Normal vai pela transposta da inversa, para continuar perpendicular a superficie.
    hit.normal = normalize(toLocal_.transpose().applyToVector(hit.normal));
    return true;
}

AABB AffineShape::bounds() const {
    const AABB local = shape_->bounds();
    const Vec3 first = toWorld_.applyToPoint(local.min);
    AABB box{first, first};
    for (int i = 1; i < 8; ++i) {
        box.expand(toWorld_.applyToPoint({(i & 1) ? local.max.x : local.min.x,
                                          (i & 2) ? local.max.y : local.min.y,
                                          (i & 4) ? local.max.z : local.min.z}));
    }
    return box;
}

void AffineShape::transform(const Mat4& m) {
    toWorld_ = m * toWorld_;
    toLocal_ = toWorld_.inverse();
}

bool AffineShape::canTransform(const Mat4& m) const {
    return std::abs((m * toWorld_).determinant()) >= Mat4::kSingularEpsilon;
}

std::unique_ptr<Shape> AffineShape::clone() const {
    auto copy = std::make_unique<AffineShape>(shape_->clone());
    copy->toWorld_ = toWorld_;
    copy->toLocal_ = toLocal_;
    return copy;
}
