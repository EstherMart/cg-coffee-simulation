#pragma once
#include "geometry/Shape.h"

class Sphere : public Shape {
public:
    Sphere(const Vec3& center, double radius) : center_(center), radius_(radius) {}

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const override;
    AABB bounds() const override;

private:
    Vec3 center_;
    double radius_;
};
