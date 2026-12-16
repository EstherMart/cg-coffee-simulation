#pragma once
#include "geometry/Shape.h"
#include "geometry/Similarity.h"
#include "math/Mat4.h"

class Sphere : public Shape {
public:
    Sphere(const Vec3& center, double radius) : center_(center), radius_(radius) {}

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const override;
    AABB bounds() const override;

    // Aplica uma transformacao que preserva a forma (translacao, rotacao,
    // espelho, escala uniforme): centro como ponto, raio multiplicado pela escala.
    // Lanca std::invalid_argument para qualquer outra; a forma fica intacta.
    void transform(const Mat4& m) override;
    // So semelhancas mantem a forma (ver geometry/Similarity.h). Para as outras, a cena
    // embrulha a forma em AffineShape.
    bool canTransform(const Mat4& m) const override { return isSimilarity(m); }
    std::unique_ptr<Shape> clone() const override { return std::make_unique<Sphere>(*this); }

private:
    Vec3 center_;
    double radius_;
};
