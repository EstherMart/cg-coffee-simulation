#pragma once
#include "geometry/Shape.h"
#include "geometry/Similarity.h"
#include "math/Mat4.h"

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

    // Aplica uma transformacao que preserva a forma (translacao, rotacao,
    // espelho, escala uniforme): base como ponto, eixo como vetor, raio e
    // altura multiplicados pela escala.
    // Lanca std::invalid_argument para qualquer outra; a forma fica intacta.
    void transform(const Mat4& m) override;
    // So semelhancas mantem a forma (ver geometry/Similarity.h). Para as outras, a cena
    // embrulha a forma em AffineShape.
    bool canTransform(const Mat4& m) const override { return isSimilarity(m); }
    std::unique_ptr<Shape> clone() const override { return std::make_unique<Cylinder>(*this); }

private:
    Vec3 base_;  // centro da tampa inferior
    Vec3 axis_;  // unitario
    double radius_;
    double height_;
};
