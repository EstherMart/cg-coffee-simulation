#pragma once
#include "geometry/Shape.h"

// Cone com base circular fechada e eixo arbitrario, da base ate o apice.
class Cone : public Shape {
public:
    // Eixo paralelo a Y, apice no topo.
    Cone(const Vec3& baseCenter, double radius, double height)
        : Cone(baseCenter, Vec3(0, 1, 0), radius, height) {}
    // `axis` vai da base para o apice e e normalizado aqui.
    // Lanca std::invalid_argument se o eixo for nulo.
    Cone(const Vec3& baseCenter, const Vec3& axis, double radius, double height);

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const override;
    AABB bounds() const override;

private:
    Vec3 base_;  // centro da base
    Vec3 axis_;  // unitario
    double radius_;
    double height_;
};
