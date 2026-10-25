#include <memory>
#include <stdexcept>

#include "Check.h"
#include "geometry/Cone.h"
#include "geometry/Cylinder.h"
#include "geometry/Sphere.h"
#include "geometry/TriangleMesh.h"
#include "transform/Transform.h"

namespace {
constexpr double kFar = 1e9;

bool cast(const Shape& shape, const Vec3& origin, const Vec3& direction, HitRecord& hit) {
    return shape.intersect({origin, normalize(direction)}, 1e-4, kFar, hit);
}

void sphereHitAndMiss() {
    const Sphere sphere({0, 0, 0}, 1);
    HitRecord hit;
    CHECK(cast(sphere, {0, 0, 5}, {0, 0, -1}, hit));
    CHECK_NEAR(hit.t, 4.0);
    CHECK_NEAR(hit.normal.z, 1.0);
    CHECK(!cast(sphere, {0, 2, 5}, {0, 0, -1}, hit));
}

void cylinderSideAndCap() {
    const Cylinder cylinder({0, 0, 0}, 1, 2);
    HitRecord hit;
    CHECK(cast(cylinder, {5, 1, 0}, {-1, 0, 0}, hit));
    CHECK_NEAR(hit.t, 4.0);
    CHECK_NEAR(hit.normal.x, 1.0);

    CHECK(cast(cylinder, {0, 5, 0}, {0, -1, 0}, hit));  // tampa superior
    CHECK_NEAR(hit.t, 3.0);
    CHECK_NEAR(hit.normal.y, 1.0);

    CHECK(!cast(cylinder, {5, 3, 0}, {-1, 0, 0}, hit));  // acima do topo
}

void coneSideAndBase() {
    const Cone cone({0, 0, 0}, 1, 2);  // apice em (0, 2, 0)
    HitRecord hit;
    CHECK(cast(cone, {5, 0.5, 0}, {-1, 0, 0}, hit));  // raio em y = 0.5 vale 0.75
    CHECK_NEAR(hit.point.x, 0.75);

    CHECK(cast(cone, {0, -5, 0}, {0, 1, 0}, hit));  // base
    CHECK_NEAR(hit.t, 5.0);
    CHECK_NEAR(hit.normal.y, -1.0);

    CHECK(!cast(cone, {5, 2.5, 0}, {-1, 0, 0}, hit));  // acima do apice
}

void boxFaces() {
    const TriangleMesh box = TriangleMesh::box({0, 0, 0}, {1, 1, 1});
    HitRecord hit;
    CHECK(cast(box, {0.5, 0.5, 5}, {0, 0, -1}, hit));
    CHECK_NEAR(hit.t, 4.0);
    CHECK_NEAR(std::abs(hit.normal.z), 1.0);
    CHECK(!cast(box, {2, 0.5, 5}, {0, 0, -1}, hit));
}

void closestHitKeepsNearest() {
    const TriangleMesh box = TriangleMesh::box({0, 0, 0}, {1, 1, 1});
    HitRecord hit;
    // Com tMax abaixo da primeira face, nada deve ser aceito.
    CHECK(!box.intersect({{0.5, 0.5, 5}, {0, 0, -1}}, 1e-4, 3.0, hit));
}

void hitRecordUvStartsAtZero() {
    const HitRecord hit;
    CHECK_NEAR(hit.u, 0.0);
    CHECK_NEAR(hit.v, 0.0);
}

void acceptResetsUv() {
    const Ray ray{{0, 0, 0}, {0, 0, 1}};
    HitRecord hit;
    // Simula uma forma anterior que deixou UV preenchido.
    hit.u = 0.4;
    hit.v = 0.7;
    CHECK(hit.accept(ray, 2.0, {0, 0, -1}, 1e-4, kFar));
    CHECK_NEAR(hit.u, 0.0);
    CHECK_NEAR(hit.v, 0.0);

    // Ponto rejeitado nao mexe no registro.
    hit.u = 0.4;
    CHECK(!hit.accept(ray, 5.0, {0, 0, -1}, 1e-4, 3.0));
    CHECK_NEAR(hit.u, 0.4);
}

void checkBox(const AABB& box, const Vec3& min, const Vec3& max) {
    CHECK_NEAR(box.min.x, min.x);
    CHECK_NEAR(box.min.y, min.y);
    CHECK_NEAR(box.min.z, min.z);
    CHECK_NEAR(box.max.x, max.x);
    CHECK_NEAR(box.max.y, max.y);
    CHECK_NEAR(box.max.z, max.z);
}

void sphereBoundsIsCenterPlusMinusRadius() {
    checkBox(Sphere({1, 2, 3}, 0.5).bounds(), {0.5, 1.5, 2.5}, {1.5, 2.5, 3.5});
}

void cylinderBoundsCoversBaseTopAndRadius() {
    checkBox(Cylinder({1, 2, 3}, 0.5, 4).bounds(), {0.5, 2, 2.5}, {1.5, 6, 3.5});
}

void coneBoundsCoversBaseApexAndRadius() {
    checkBox(Cone({1, 2, 3}, 0.5, 4).bounds(), {0.5, 2, 2.5}, {1.5, 6, 3.5});
}

void meshBoundsIsMinMaxOfVertices() {
    // Vertices fora de ordem: a caixa nao pode depender do primeiro vertice.
    const TriangleMesh mesh({{2, -1, 5}, {-3, 4, 0}, {1, 1, 7}}, {{0, 1, 2}});
    checkBox(mesh.bounds(), {-3, -1, 0}, {2, 4, 7});
    checkBox(TriangleMesh::box({0.1, 0.2, 0.3}, {1, 2, 3}).bounds(), {0.1, 0.2, 0.3}, {1, 2, 3});
}
void checkVec3Near(const Vec3& a, const Vec3& b) {
    CHECK_NEAR(a.x, b.x);
    CHECK_NEAR(a.y, b.y);
    CHECK_NEAR(a.z, b.z);
}

// Criterio #8: caixa transladada e atingida no novo lugar e nao no antigo.
void translatedBoxIsHitInNewPlace() {
    TriangleMesh box = TriangleMesh::box({0, 0, 0}, {1, 1, 1});
    box.transform(translate(3, 0, 0));
    HitRecord hit;
    CHECK(!cast(box, {0.5, 0.5, 5}, {0, 0, -1}, hit));
    CHECK(cast(box, {3.5, 0.5, 5}, {0, 0, -1}, hit));
    CHECK_NEAR(hit.t, 4.0);
    checkVec3Near(hit.normal, {0, 0, 1});
}

// Criterio #8: caixa rotacionada 45 graus em y e atingida com a normal esperada.
void rotatedBoxHasExpectedNormal() {
    TriangleMesh box = TriangleMesh::box({-0.5, -0.5, -0.5}, {0.5, 0.5, 0.5});
    box.transform(rotateY(45));
    // A face +X passa a olhar para (cos 45, 0, -sin 45).
    const double h = std::sqrt(0.5);
    const Vec3 faceNormal(h, 0, -h);
    HitRecord hit;
    CHECK(cast(box, faceNormal * 5, -faceNormal, hit));
    CHECK_NEAR(hit.t, 4.5);
    checkVec3Near(hit.normal, faceNormal);
    // Um raio pelo eixo x, que pegaria a face +X antes de girar, agora bate na quina.
    CHECK(cast(box, {5, 0, 0}, {-1, 0, 0}, hit));
    CHECK_NEAR(hit.point.x, h);
}

// Criterio #8: bounds() reflete a malha transformada.
void transformedMeshBoundsFollowVertices() {
    TriangleMesh moved = TriangleMesh::box({0, 0, 0}, {1, 1, 1});
    moved.transform(translate(1, 2, 3));
    checkBox(moved.bounds(), {1, 2, 3}, {2, 3, 4});

    TriangleMesh rotated = TriangleMesh::box({-0.5, -0.5, -0.5}, {0.5, 0.5, 0.5});
    rotated.transform(rotateY(45));
    const double h = std::sqrt(0.5);
    checkBox(rotated.bounds(), {-h, -0.5, -h}, {h, 0.5, h});

    // Escala nao uniforme e permitida em malhas.
    TriangleMesh stretched = TriangleMesh::box({0, 0, 0}, {1, 1, 1});
    stretched.transform(scale(2, 1, 0.5));
    checkBox(stretched.bounds(), {0, 0, 0}, {2, 1, 0.5});
}

// Normal de cada face da caixa aponta para fora do centro dado.
void checkBoxNormalsPointOutward(const TriangleMesh& box, const Vec3& center) {
    const Vec3 directions[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
                                {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (const Vec3& direction : directions) {
        HitRecord hit;
        CHECK(cast(box, center + direction * 5, -direction, hit));
        checkVec3Near(hit.normal, direction);
    }
}

// Espelho (det < 0): as faces sao reordenadas e a normal continua para fora.
void mirroredBoxKeepsOutwardNormals() {
    TriangleMesh box = TriangleMesh::box({1, 1, 1}, {2, 2, 2});
    checkBoxNormalsPointOutward(box, {1.5, 1.5, 1.5});
    box.transform(scale(-1, 1, 1));
    checkBoxNormalsPointOutward(box, {-1.5, 1.5, 1.5});
    // Espelhar de novo volta ao lugar e a orientacao original.
    box.transform(scale(-1, 1, 1));
    checkBoxNormalsPointOutward(box, {1.5, 1.5, 1.5});
}

// Criterio #9: cilindro com eixo X e atingido pela lateral e pelas tampas
// com as normais corretas.
void xAxisCylinderSideAndCaps() {
    const Cylinder cylinder({0, 0, 0}, {1, 0, 0}, 1, 2);  // de x = 0 ate x = 2
    HitRecord hit;
    CHECK(cast(cylinder, {1, 5, 0}, {0, -1, 0}, hit));  // lateral, por cima
    CHECK_NEAR(hit.t, 4.0);
    checkVec3Near(hit.normal, {0, 1, 0});
    CHECK(cast(cylinder, {0.5, 0, -5}, {0, 0, 1}, hit));  // lateral, pela frente
    CHECK_NEAR(hit.t, 4.0);
    checkVec3Near(hit.normal, {0, 0, -1});

    CHECK(cast(cylinder, {5, 0.3, 0}, {-1, 0, 0}, hit));  // tampa superior
    CHECK_NEAR(hit.t, 3.0);
    checkVec3Near(hit.normal, {1, 0, 0});
    CHECK(cast(cylinder, {-5, 0.3, 0}, {1, 0, 0}, hit));  // tampa inferior
    CHECK_NEAR(hit.t, 5.0);
    checkVec3Near(hit.normal, {-1, 0, 0});

    CHECK(!cast(cylinder, {2.5, 5, 0}, {0, -1, 0}, hit));   // alem da tampa
    CHECK(!cast(cylinder, {5, 1.5, 0}, {-1, 0, 0}, hit));   // fora do raio
    CHECK(!cast(cylinder, {1, 5, 0}, {1, 0, 0}, hit));      // paralelo, por fora

    checkBox(cylinder.bounds(), {0, -1, -1}, {2, 1, 1});
}

// O eixo e normalizado e um eixo nulo e rejeitado.
void axisIsNormalizedAndMustBeNonZero() {
    const Cylinder cylinder({0, 0, 0}, {3, 0, 0}, 1, 2);
    checkBox(cylinder.bounds(), {0, -1, -1}, {2, 1, 1});
    bool threw = false;
    try {
        Cone({0, 0, 0}, {0, 0, 0}, 1, 1);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

// Criterio #9: cone com eixo inclinado e atingido pela lateral e pela base.
void tiltedConeSideAndBase() {
    const double h = std::sqrt(0.5);
    const Vec3 axis(h, h, 0);  // 45 graus entre +X e +Y
    const Vec3 side(0, 0, 1);  // perpendicular ao eixo
    const Cone cone({0, 0, 0}, {1, 1, 0}, 1, 2);
    HitRecord hit;

    // Na metade da altura o raio vale 0.5.
    CHECK(cast(cone, axis * 1 + side * 5, -side, hit));
    CHECK_NEAR(hit.t, 4.5);
    checkVec3Near(hit.point, axis * 1 + side * 0.5);
    // Normal perpendicular a geratriz: (2 * lado + eixo) / sqrt(5).
    checkVec3Near(hit.normal, (side * 2 + axis) / std::sqrt(5.0));

    CHECK(cast(cone, axis * -5 + side * 0.3, axis, hit));  // base
    CHECK_NEAR(hit.t, 5.0);
    checkVec3Near(hit.normal, -axis);

    CHECK(!cast(cone, axis * 2.5 + side * 5, -side, hit));  // alem do apice
    CHECK(!cast(cone, axis * 1 + Vec3(h, -h, 0) * 0.6 + side * 5, -side, hit));  // fora do raio

    // Caixa: disco da base, inclinado, mais o apice em (sqrt 2, sqrt 2, 0).
    checkBox(cone.bounds(), {-h, -h, -1}, {2 * h, 2 * h, 1});
}

// Cilindro inclinado: lateral com a normal radial e caixa das duas tampas.
void tiltedCylinderSideAndBounds() {
    const double h = std::sqrt(0.5);
    const Vec3 axis(0, h, h);
    const Cylinder cylinder({0, 0, 0}, {0, 1, 1}, 1, 2);
    HitRecord hit;
    CHECK(cast(cylinder, axis + Vec3(5, 0, 0), {-1, 0, 0}, hit));
    CHECK_NEAR(hit.t, 4.0);
    checkVec3Near(hit.normal, {1, 0, 0});
    // Topo em (0, 2h, 2h); cada tampa se estende 1 em x e h em y e z.
    checkBox(cylinder.bounds(), {-1, -h, -h}, {1, 3 * h, 3 * h});
}
}  // namespace

int main() {
    sphereHitAndMiss();
    cylinderSideAndCap();
    coneSideAndBase();
    boxFaces();
    closestHitKeepsNearest();
    hitRecordUvStartsAtZero();
    acceptResetsUv();
    sphereBoundsIsCenterPlusMinusRadius();
    cylinderBoundsCoversBaseTopAndRadius();
    coneBoundsCoversBaseApexAndRadius();
    meshBoundsIsMinMaxOfVertices();
    translatedBoxIsHitInNewPlace();
    rotatedBoxHasExpectedNormal();
    transformedMeshBoundsFollowVertices();
    mirroredBoxKeepsOutwardNormals();
    xAxisCylinderSideAndCaps();
    axisIsNormalizedAndMustBeNonZero();
    tiltedConeSideAndBase();
    tiltedCylinderSideAndBounds();
    return 0;
}
