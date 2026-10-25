#pragma once
#include "geometry/Shape.h"

// Cone com base circular fechada, eixo paralelo a Y e apice no topo.
class Cone : public Shape {
public:
    Cone(const Vec3& baseCenter, double radius, double height)
        : base_(baseCenter), radius_(radius), height_(height) {}

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const override;
    AABB bounds() const override;

private:
    Vec3 base_;  // centro da base
    double radius_;
    double height_;
};
