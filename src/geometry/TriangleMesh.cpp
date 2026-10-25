#include "geometry/TriangleMesh.h"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace {
// UV dos cantos a, b, c, d de um quadrilatero (convencao OpenGL, v para cima).
constexpr TexCoord kQuadUv[4] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
}  // namespace

TriangleMesh::TriangleMesh(std::vector<Vec3> vertices, std::vector<std::array<int, 3>> faces,
                           std::vector<FaceUv> faceUvs)
    : vertices_(std::move(vertices)), faces_(std::move(faces)), faceUvs_(std::move(faceUvs)) {
    if (!faceUvs_.empty() && faceUvs_.size() != faces_.size()) {
        throw std::invalid_argument("faceUvs precisa ter um item por face");
    }
}

bool TriangleMesh::intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const {
    constexpr double kEpsilon = 1e-12;
    bool found = false;
    double limit = tMax;

    // Moller-Trumbore para cada triangulo.
    for (std::size_t i = 0; i < faces_.size(); ++i) {
        const auto& face = faces_[i];
        const Vec3& v0 = vertices_[face[0]];
        const Vec3 e1 = vertices_[face[1]] - v0;
        const Vec3 e2 = vertices_[face[2]] - v0;

        const Vec3 p = cross(ray.direction, e2);
        const double det = dot(e1, p);
        if (std::abs(det) < kEpsilon) continue;  // raio paralelo ao triangulo

        const double invDet = 1.0 / det;
        const Vec3 s = ray.origin - v0;
        // Coordenadas baricentricas: ponto = (1 - b1 - b2) v0 + b1 v1 + b2 v2.
        const double b1 = dot(s, p) * invDet;
        if (b1 < 0 || b1 > 1) continue;

        const Vec3 q = cross(s, e1);
        const double b2 = dot(ray.direction, q) * invDet;
        if (b2 < 0 || b1 + b2 > 1) continue;

        if (hit.accept(ray, dot(e2, q) * invDet, normalize(cross(e1, e2)), tMin, limit)) {
            limit = hit.t;
            found = true;
            // UV: media dos UV dos cantos com os mesmos pesos baricentricos.
            if (!faceUvs_.empty()) {
                const FaceUv& uv = faceUvs_[i];
                const double b0 = 1 - b1 - b2;
                hit.u = b0 * uv[0].u + b1 * uv[1].u + b2 * uv[2].u;
                hit.v = b0 * uv[0].v + b1 * uv[1].v + b2 * uv[2].v;
            }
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
        for (auto& uv : faceUvs_) std::swap(uv[1], uv[2]);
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
    // UV: cada lado recebe o quadrado inteiro, visto de fora sem espelhar. Cantos de
    // cada lado (UV (0,0), (1,0), (1,1), (0,1)): nas laterais, v = 0 embaixo e u
    // cresce para a direita de quem olha de fora; no topo (visto de cima) u vai para
    // +X e v para -Z; no fundo (visto de baixo) u vai para +X e v para +Z, como nas
    // tampas do cilindro.
    constexpr int kSideCorners[6][4] = {
        {1, 0, 2, 3},  // z = min
        {4, 5, 7, 6},  // z = max
        {0, 4, 6, 2},  // x = min
        {5, 1, 3, 7},  // x = max
        {0, 1, 5, 4},  // y = min
        {6, 7, 3, 2},  // y = max
    };
    std::vector<FaceUv> faceUvs;
    for (std::size_t f = 0; f < faces.size(); ++f) {
        const int* corners = kSideCorners[f / 2];  // dois triangulos por lado
        FaceUv uv;
        for (int k = 0; k < 3; ++k) {
            for (int c = 0; c < 4; ++c) {
                if (corners[c] == faces[f][k]) uv[k] = kQuadUv[c];
            }
        }
        faceUvs.push_back(uv);
    }
    return TriangleMesh(std::move(vertices), faces, std::move(faceUvs));
}

TriangleMesh TriangleMesh::quad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
    const std::vector<FaceUv> faceUvs = {{kQuadUv[0], kQuadUv[1], kQuadUv[2]},
                                         {kQuadUv[0], kQuadUv[2], kQuadUv[3]}};
    return TriangleMesh({a, b, c, d}, {{0, 1, 2}, {0, 2, 3}}, faceUvs);
}
