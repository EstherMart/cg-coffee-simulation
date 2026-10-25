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

    // `faceUvs` e opcional: vazio deixa u = v = 0 em todo ponto; senao precisa
    // ter um item por face (lanca std::invalid_argument se nao tiver). O UV e
    // por canto de face, e nao por vertice, para vertices compartilhados poderem
    // ter UV diferente em cada face (como nas arestas da caixa).
    TriangleMesh(std::vector<Vec3> vertices, std::vector<std::array<int, 3>> faces,
                 std::vector<FaceUv> faceUvs = {});

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const override;
    // Minimo e maximo dos vertices (caixa vazia em zero se nao houver vertices).
    AABB bounds() const override;

    // Aplica a matriz (afim) em todos os vertices. Aceita qualquer transformacao,
    // inclusive cisalhamento e escala nao uniforme. Se det < 0 (espelho), inverte
    // a ordem dos vertices de cada face (e dos seus UV) para a normal continuar
    // para fora.
    void transform(const Mat4& m);

    // Paralelepipedo alinhado aos eixos, de `min` ate `max`. Cada face recebe o
    // quadrado de UV inteiro (ver box() no .cpp).
    static TriangleMesh box(const Vec3& min, const Vec3& max);
    // Quadrilatero plano com vertices a, b, c, d em ordem, com UV (0,0), (1,0),
    // (1,1) e (0,1) nesses cantos.
    static TriangleMesh quad(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d);

private:
    std::vector<Vec3> vertices_;
    std::vector<std::array<int, 3>> faces_;
    std::vector<FaceUv> faceUvs_;  // vazio ou um por face
};
