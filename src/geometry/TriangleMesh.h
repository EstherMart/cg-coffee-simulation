#pragma once
#include <array>
#include <vector>

#include "geometry/Shape.h"

// Malha de triangulos com sombreamento plano (uma normal por face).
class TriangleMesh : public Shape {
public:
    TriangleMesh(std::vector<Vec3> vertices, std::vector<std::array<int, 3>> faces)
        : vertices_(std::move(vertices)), faces_(std::move(faces)) {}

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const override;
    // Minimo e maximo dos vertices (caixa vazia em zero se nao houver vertices).
    AABB bounds() const override;

    // Paralelepipedo alinhado aos eixos, de `min` ate `max`.
    static TriangleMesh box(const Vec3& min, const Vec3& max);
    // Quadrilatero plano com vertices a, b, c, d em ordem.
    static TriangleMesh quad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d);

private:
    std::vector<Vec3> vertices_;
    std::vector<std::array<int, 3>> faces_;
};
