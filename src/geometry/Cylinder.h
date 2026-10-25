#pragma once
#include "geometry/Shape.h"

// Cilindro fechado (com tampas), eixo paralelo a Y.
// Orientacoes arbitrarias virao das transformacoes.
class Cylinder : public Shape {
public:
    Cylinder(const Vec3& baseCenter, double radius, double height)
        : base_(baseCenter), radius_(radius), height_(height) {}

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const override;
    AABB bounds() const override;

private:
    Vec3 base_;  // centro da tampa inferior
    double radius_;
    double height_;
};
