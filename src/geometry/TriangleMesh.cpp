#include "geometry/TriangleMesh.h"

#include <cmath>
#include <utility>

bool TriangleMesh::intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const {
    constexpr double kEpsilon = 1e-12;
    bool found = false;
    double limit = tMax;

    // Moller-Trumbore para cada triangulo.
    for (const auto& face : faces_) {
        const Vec3& v0 = vertices_[face[0]];
        const Vec3 e1 = vertices_[face[1]] - v0;
        const Vec3 e2 = vertices_[face[2]] - v0;

        const Vec3 p = cross(ray.direction, e2);
        const double det = dot(e1, p);
        if (std::abs(det) < kEpsilon) continue;  // raio paralelo ao triangulo

        const double invDet = 1.0 / det;
        const Vec3 s = ray.origin - v0;
        const double u = dot(s, p) * invDet;
        if (u < 0 || u > 1) continue;

        const Vec3 q = cross(s, e1);
        const double v = dot(ray.direction, q) * invDet;
        if (v < 0 || u + v > 1) continue;

        if (hit.accept(ray, dot(e2, q) * invDet, normalize(cross(e1, e2)), tMin, limit)) {
            limit = hit.t;
            found = true;
        }
    }
    return found;
}

AABB TriangleMesh::bounds() const {
    if (vertices_.empty()) return {};
    AABB box{vertices_[0], vertices_[0]};
    for (const Vec3& vertex : vertices_) box.expand(vertex);
    return box;
}

void TriangleMesh::transform(const Mat4& m) {
    for (Vec3& vertex : vertices_) vertex = m.applyToPoint(vertex);
    // A normal vem de cross(e1, e2): com det < 0 ela inverteria, entao troca a ordem.
    if (m.determinant() < 0) {
        for (auto& face : faces_) std::swap(face[1], face[2]);
    }
}

TriangleMesh TriangleMesh::box(const Vec3& min, const Vec3& max) {
    // Vertice i: bit 0 escolhe x, bit 1 escolhe y, bit 2 escolhe z.
    std::vector<Vec3> vertices;
    for (int i = 0; i < 8; ++i) {
        vertices.emplace_back((i & 1) ? max.x : min.x, (i & 2) ? max.y : min.y,
                              (i & 4) ? max.z : min.z);
    }
    const std::vector<std::array<int, 3>> faces = {
        {0, 2, 3}, {0, 3, 1},  // z = min
        {4, 5, 7}, {4, 7, 6},  // z = max
        {0, 4, 6}, {0, 6, 2},  // x = min
        {1, 3, 7}, {1, 7, 5},  // x = max
        {0, 1, 5}, {0, 5, 4},  // y = min
        {2, 6, 7}, {2, 7, 3},  // y = max
    };
    return TriangleMesh(std::move(vertices), faces);
}

TriangleMesh TriangleMesh::quad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
    return TriangleMesh({a, b, c, d}, {{0, 1, 2}, {0, 2, 3}});
}
