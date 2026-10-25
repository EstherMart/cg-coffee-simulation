#pragma once
#include "geometry/Shape.h"

// Cilindro fechado (com tampas), com eixo arbitrario.
class Cylinder : public Shape {
public:
    // Eixo paralelo a Y.
    Cylinder(const Vec3& baseCenter, double radius, double height)
        : Cylinder(baseCenter, Vec3(0, 1, 0), radius, height) {}
    // `axis` vai da tampa inferior para a superior e e normalizado aqui.
    // Lanca std::invalid_argument se o eixo for nulo.
    Cylinder(const Vec3& baseCenter, const Vec3& axis, double radius, double height);

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const override;
    AABB bounds() const override;

private:
    Vec3 base_;  // centro da tampa inferior
    Vec3 axis_;  // unitario
    double radius_;
    double height_;
};
