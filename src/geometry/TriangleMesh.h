#pragma once
#include <array>
#include <vector>

#include "geometry/Shape.h"
#include "math/Mat4.h"

// Coordenada de textura de um canto de face.
struct TexCoord {
    double u = 0;
    double v = 0;
};

// Malha de triangulos com sombreamento plano (uma normal por face).
class TriangleMesh : public Shape {
public:
    // UV dos tres cantos de uma face, na mesma ordem dos vertices dela.
    using FaceUv = std::array<TexCoord, 3>;

    // `faceUvs` (opcional): UV dos cantos de cada face; vazio deixa UV = 0.
    TriangleMesh(std::vector<Vec3> vertices, std::vector<std::array<int, 3>> faces,
                 std::vector<FaceUv> faceUvs = {});

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const override;
    // Minimo e maximo dos vertices (caixa vazia em zero se nao houver vertices).
    AABB bounds() const override;

    // Aplica a matriz em todos os vertices; com espelho (det < 0) reordena as faces.
    void transform(const Mat4& m) override;
    // Malha aceita qualquer matriz afim inversivel (inclusive cisalhamento).
    bool canTransform(const Mat4& m) const override { return m.determinant() != 0.0; }
    std::unique_ptr<Shape> clone() const override { return std::make_unique<TriangleMesh>(*this); }

    // Paralelepipedo alinhado aos eixos, de `min` ate `max`.
    static TriangleMesh box(const Vec3& min, const Vec3& max);
    // Quadrilatero plano com vertices a, b, c, d em ordem (UV 0,0 / 1,0 / 1,1 / 0,1).
    static TriangleMesh quad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d);

private:
    std::vector<Vec3> vertices_;
    std::vector<std::array<int, 3>> faces_;
    std::vector<FaceUv> faceUvs_;  // vazio ou um por face
};
