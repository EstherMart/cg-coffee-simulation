#include <functional>
#include <memory>
#include <stdexcept>

#include "Check.h"
#include "geometry/Axis.h"
#include "geometry/Cone.h"
#include "geometry/Cylinder.h"
#include "geometry/Similarity.h"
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

// Criterio #10: esfera transladada e escalada uniformemente e atingida no lugar
// e com o raio esperados.
void sphereTranslatedAndScaled() {
    Sphere sphere({0, 0, 0}, 1);
    sphere.transform(translate(3, 2, 1) * scale(2));  // centro (3, 2, 1), raio 2
    HitRecord hit;
    CHECK(!cast(sphere, {0, 0, 5}, {0, 0, -1}, hit));  // lugar antigo
    CHECK(cast(sphere, {3, 2, 10}, {0, 0, -1}, hit));
    CHECK_NEAR(hit.t, 7.0);
    checkVec3Near(hit.normal, {0, 0, 1});
    CHECK(cast(sphere, {4.9, 2, 10}, {0, 0, -1}, hit));   // dentro do raio 2
    CHECK(!cast(sphere, {5.1, 2, 10}, {0, 0, -1}, hit));  // fora do raio 2
    checkBox(sphere.bounds(), {1, 0, -1}, {5, 4, 3});
}

// Criterio #10: cilindro rotacionado 90 graus em z passa a ter eixo X e e
// atingido como tal. rotateZ(90) leva +Y em -X: o topo vai para x = -2.
void cylinderRotatedAroundZHasXAxis() {
    Cylinder cylinder({0, 0, 0}, 1, 2);
    cylinder.transform(rotateZ(90));
    HitRecord hit;
    CHECK(cast(cylinder, {-1, 5, 0}, {0, -1, 0}, hit));  // lateral
    CHECK_NEAR(hit.t, 4.0);
    checkVec3Near(hit.normal, {0, 1, 0});
    CHECK(cast(cylinder, {-5, 0.3, 0}, {1, 0, 0}, hit));  // tampa superior
    CHECK_NEAR(hit.t, 3.0);
    checkVec3Near(hit.normal, {-1, 0, 0});
    CHECK(cast(cylinder, {5, 0.3, 0}, {-1, 0, 0}, hit));  // tampa inferior
    CHECK_NEAR(hit.t, 5.0);
    checkVec3Near(hit.normal, {1, 0, 0});
    CHECK(!cast(cylinder, {-1, 5, 1.5}, {0, -1, 0}, hit));  // fora do raio
    CHECK(!cast(cylinder, {0.5, 5, 0}, {0, -1, 0}, hit));   // onde ficava o cilindro vertical
    checkBox(cylinder.bounds(), {-2, -1, -1}, {0, 1, 1});
}

// Cone transladado, escalado e espelhado: apice para baixo, normais para fora.
void coneTransformKeepsShape() {
    Cone cone({0, 0, 0}, 1, 2);
    cone.transform(translate(5, 5, 5) * scale(1, -1, 1) * scale(0.5));
    // Base em (5, 5, 5) com raio 0.5; apice em (5, 4, 5).
    HitRecord hit;
    CHECK(cast(cone, {5, 10, 5}, {0, -1, 0}, hit));  // base, agora virada para cima
    CHECK_NEAR(hit.t, 5.0);
    checkVec3Near(hit.normal, {0, 1, 0});
    CHECK(cast(cone, {10, 4.5, 5}, {-1, 0, 0}, hit));  // lateral na metade: raio 0.25
    CHECK_NEAR(hit.point.x, 5.25);
    CHECK(hit.normal.x > 0 && hit.normal.y < 0);
    CHECK_NEAR(length(hit.normal), 1.0);
    checkBox(cone.bounds(), {4.5, 4, 4.5}, {5.5, 5, 5.5});
}

bool rejects(const std::function<void()>& action) {
    try {
        action();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

// Criterio #10: escala nao uniforme em esfera e rejeitada; cisalhamento,
// projecao e matriz singular tambem, nas tres formas, sem alterar a forma.
void nonShapePreservingTransformsAreRejected() {
    Sphere sphere({0, 0, 0}, 1);
    CHECK(rejects([&] { sphere.transform(scale(1, 2, 1)); }));
    CHECK(rejects([&] { sphere.transform(shearXY(0.5)); }));
    CHECK(rejects([&] { sphere.transform(scale(0)); }));
    Mat4 projective = Mat4::identity();
    projective.m[3][2] = 1;
    CHECK(rejects([&] { sphere.transform(projective); }));
    checkBox(sphere.bounds(), {-1, -1, -1}, {1, 1, 1});  // intacta

    Cylinder cylinder({0, 0, 0}, 1, 2);
    CHECK(rejects([&] { cylinder.transform(scale(2, 1, 2)); }));
    CHECK(rejects([&] { cylinder.transform(shearXY(0.5)); }));
    checkBox(cylinder.bounds(), {-1, 0, -1}, {1, 2, 1});

    Cone cone({0, 0, 0}, 1, 2);
    CHECK(rejects([&] { cone.transform(scale(1, 1, 3)); }));
    CHECK(rejects([&] { cone.transform(shearXY(-1)); }));
    checkBox(cone.bounds(), {-1, 0, -1}, {1, 2, 1});

    // Criterio #12: cisalhamento em qualquer par de eixos vale so para malhas.
    for (Mat4 (*shear)(double) : {shearXY, shearXZ, shearYX, shearYZ, shearZX, shearZY}) {
        CHECK(rejects([&] { sphere.transform(shear(0.5)); }));
        CHECK(rejects([&] { cylinder.transform(shear(0.5)); }));
        CHECK(rejects([&] { cone.transform(shear(0.5)); }));
        TriangleMesh mesh = TriangleMesh::box({0, 0, 0}, {1, 1, 1});
        mesh.transform(shear(0.5));  // aceita
    }
    checkBox(sphere.bounds(), {-1, -1, -1}, {1, 1, 1});
    checkBox(cylinder.bounds(), {-1, 0, -1}, {1, 2, 1});
    checkBox(cone.bounds(), {-1, 0, -1}, {1, 2, 1});
}

// Translacao, rotacao, espelho e escala uniforme sao aceitos, com o fator certo.
void similarityScaleAcceptsShapePreservingTransforms() {
    CHECK_NEAR(similarityScale(Mat4::identity()), 1.0);
    CHECK_NEAR(similarityScale(translate(1, 2, 3) * rotateX(30) * rotateY(-70)), 1.0);
    CHECK_NEAR(similarityScale(scale(-1, 1, 1)), 1.0);
    CHECK_NEAR(similarityScale(rotateZ(15) * scale(2.5)), 2.5);
    CHECK_NEAR(similarityScale(scale(-3)), 3.0);
}

// u e periodico: perto da costura, 0 e 1 - epsilon sao o mesmo ponto.
void checkUv(const HitRecord& hit, double u, double v) {
    CHECK(hit.u >= 0 && hit.u < 1);
    const double du = std::abs(hit.u - u);
    CHECK(std::fmin(du, 1 - du) < 1e-6);
    CHECK_NEAR(hit.v, v);
}

// Criterio #14: polo de cima v = 1, polo de baixo v = 0, equador v = 0.5;
// ponto +X do equador tem u = 0.
void sphereUvAtPolesAndEquator() {
    const Sphere sphere({0, 0, 0}, 1);
    HitRecord hit;
    CHECK(cast(sphere, {0, 5, 0}, {0, -1, 0}, hit));  // polo norte
    CHECK_NEAR(hit.v, 1.0);
    CHECK(cast(sphere, {0, -5, 0}, {0, 1, 0}, hit));  // polo sul
    CHECK_NEAR(hit.v, 0.0);
    CHECK(cast(sphere, {5, 0, 0}, {-1, 0, 0}, hit));  // equador, lado +X
    checkUv(hit, 0.0, 0.5);
}

// u cresce pela regra da mao direita em volta de +Y: +X, -Z, -X, +Z.
// Latitude de 30 graus da v = 0.5 + (pi / 6) / pi = 2 / 3.
void sphereUvFollowsLongitudeAndLatitude() {
    const Sphere sphere({0, 0, 0}, 1);
    HitRecord hit;
    CHECK(cast(sphere, {0, 0, -5}, {0, 0, 1}, hit));
    checkUv(hit, 0.25, 0.5);
    CHECK(cast(sphere, {-5, 0, 0}, {1, 0, 0}, hit));
    checkUv(hit, 0.5, 0.5);
    CHECK(cast(sphere, {0, 0, 5}, {0, 0, -1}, hit));
    checkUv(hit, 0.75, 0.5);
    const double c = std::sqrt(3.0) / 2;
    CHECK(cast(sphere, Vec3(0, 0.5, -c) * 5, {0, -0.5, c}, hit));
    checkUv(hit, 0.25, 2.0 / 3.0);
}

// UV relativo ao centro: esfera fora da origem e transformada mantem o mapa.
void sphereUvIsRelativeToCenter() {
    Sphere sphere({0, 0, 0}, 1);
    sphere.transform(translate(3, 2, 1) * scale(2));
    HitRecord hit;
    CHECK(cast(sphere, {3, 10, 1}, {0, -1, 0}, hit));
    CHECK_NEAR(hit.v, 1.0);
    CHECK(cast(sphere, {3, 2, -10}, {0, 0, 1}, hit));
    checkUv(hit, 0.25, 0.5);
    CHECK(hit.u >= 0 && hit.u < 1 && hit.v >= 0 && hit.v <= 1);
}

// Referencial do UV: com eixo Y, r = +X e b = -Z; eixo (quase) X usa +Z;
// r e b sempre unitarios e perpendiculares ao eixo e entre si.
void axisFrameFollowsConvention() {
    const AxisFrame y = axisFrame({0, 1, 0});
    checkVec3Near(y.r, {1, 0, 0});
    checkVec3Near(y.b, {0, 0, -1});
    const AxisFrame x = axisFrame({1, 0, 0});
    checkVec3Near(x.r, {0, 0, 1});
    checkVec3Near(x.b, {0, -1, 0});
    const Vec3 axes[3] = {normalize(Vec3(1, 1e-5, 0)), normalize(Vec3(0, 1, 1)),
                          normalize(Vec3(-2, 3, 0.5))};
    for (const Vec3& a : axes) {
        const AxisFrame f = axisFrame(a);
        CHECK_NEAR(length(f.r), 1.0);
        CHECK_NEAR(length(f.b), 1.0);
        CHECK_NEAR(dot(f.r, a), 0.0);
        CHECK_NEAR(dot(f.b, a), 0.0);
        CHECK_NEAR(dot(f.r, f.b), 0.0);
    }
}

// Criterio #15: lateral do cilindro com v = 0 na base, 1 no topo; u = 0 no
// lado +X, 0.25 em -Z, 0.5 em -X e 0.75 em +Z.
void cylinderSideUv() {
    const Cylinder cylinder({0, 0, 0}, 1, 2);
    HitRecord hit;
    CHECK(cast(cylinder, {5, 0, 0}, {-1, 0, 0}, hit));  // base da lateral, lado +X
    checkUv(hit, 0.0, 0.0);
    CHECK(cast(cylinder, {5, 2, 0}, {-1, 0, 0}, hit));  // topo da lateral
    checkUv(hit, 0.0, 1.0);
    CHECK(cast(cylinder, {0, 0.5, -5}, {0, 0, 1}, hit));
    checkUv(hit, 0.25, 0.25);
    CHECK(cast(cylinder, {-5, 1, 0}, {1, 0, 0}, hit));
    checkUv(hit, 0.5, 0.5);
    CHECK(cast(cylinder, {0, 1.5, 5}, {0, 0, -1}, hit));
    checkUv(hit, 0.75, 0.75);
}

// Tampas: mapeamento planar. Topo visto de cima: u para +X, v para -Z.
// Tampa inferior vista de baixo: u para +X, v para +Z (sem espelhar).
void cylinderCapUv() {
    const Cylinder cylinder({0, 0, 0}, 1, 2);
    HitRecord hit;
    CHECK(cast(cylinder, {0, 5, 0}, {0, -1, 0}, hit));
    checkUv(hit, 0.5, 0.5);
    CHECK(cast(cylinder, {0.5, 5, 0}, {0, -1, 0}, hit));
    checkUv(hit, 0.75, 0.5);
    CHECK(cast(cylinder, {0, 5, -0.5}, {0, -1, 0}, hit));
    checkUv(hit, 0.5, 0.75);
    CHECK(!cast(cylinder, {0.8, 5, 0.8}, {0, -1, 0}, hit));  // fora do disco
    CHECK(cast(cylinder, {0.5, -5, 0}, {0, 1, 0}, hit));
    checkUv(hit, 0.75, 0.5);
    CHECK(cast(cylinder, {0, -5, 0.5}, {0, 1, 0}, hit));
    checkUv(hit, 0.5, 0.75);
}

// Criterio #15 com eixo inclinado: o mesmo ponto no referencial local
// (angulo theta e altura h) da u = theta / (2 pi) e v = h / altura, na lateral
// e nas tampas.
void tiltedCylinderUvInLocalFrame() {
    const Vec3 base(1, 2, 3);
    const Vec3 a = normalize(Vec3(-2, 3, 0.5));
    const double radius = 0.5, height = 2;
    const Cylinder cylinder(base, a, radius, height);
    const AxisFrame f = axisFrame(a);
    const double kTwoPi = 6.283185307179586;
    const double fractions[4] = {0.0, 0.25, 0.6, 0.9};
    for (double fu : fractions) {
        const double theta = fu * kTwoPi;
        const Vec3 n = f.r * std::cos(theta) + f.b * std::sin(theta);
        for (double fv : {0.1, 0.5, 0.9}) {
            HitRecord hit;
            const Vec3 p = base + a * (fv * height) + n * radius;
            CHECK(cast(cylinder, p + n * 5, -n, hit));
            checkVec3Near(hit.point, p);
            checkUv(hit, fu, fv);
        }
    }
    HitRecord hit;
    const Vec3 top = base + a * height;
    CHECK(cast(cylinder, top + f.r * (0.5 * radius) + a * 5, -a, hit));
    checkUv(hit, 0.75, 0.5);
    CHECK(cast(cylinder, top + f.b * (0.5 * radius) + a * 5, -a, hit));
    checkUv(hit, 0.5, 0.75);
    CHECK(cast(cylinder, base + f.b * (0.5 * radius) - a * 5, a, hit));
    checkUv(hit, 0.5, 0.25);
}

// Criterio #15: cilindro rotacionado por transform() tem o mesmo UV no
// referencial do proprio eixo. rotateX(45) leva o eixo Y em (0, h, h); o
// referencial vira r = +X, b = (0, h, -h).
void rotatedCylinderUvInLocalFrame() {
    Cylinder cylinder({0, 0, 0}, 1, 2);
    cylinder.transform(translate(5, 5, 5) * rotateX(45));
    const double h = std::sqrt(0.5);
    const Vec3 base(5, 5, 5), a(0, h, h), r(1, 0, 0), b(0, h, -h);
    HitRecord hit;
    CHECK(cast(cylinder, base + r * 5, -r, hit));  // base da lateral, lado r
    checkUv(hit, 0.0, 0.0);
    CHECK(cast(cylinder, base + a * 2 + r * 5, -r, hit));  // topo da lateral
    checkUv(hit, 0.0, 1.0);
    CHECK(cast(cylinder, base + a * 1 + b * 5, -b, hit));
    checkUv(hit, 0.25, 0.5);
    CHECK(cast(cylinder, base + a * 0.5 - r * 5, r, hit));
    checkUv(hit, 0.5, 0.25);
    CHECK(cast(cylinder, base + a * 7 + b * 0.5, -a, hit));  // tampa superior
    checkUv(hit, 0.5, 0.75);
}

// Criterio #15 no cone: lateral com v = 0 na base e 1 no apice, u = 0 no lado
// +X; base com o mesmo mapeamento planar da tampa inferior do cilindro.
void coneUv() {
    const Cone cone({0, 0, 0}, 1, 2);
    HitRecord hit;
    CHECK(cast(cone, {5, 0, 0}, {-1, 0, 0}, hit));  // base da lateral, lado +X
    checkUv(hit, 0.0, 0.0);
    CHECK(cast(cone, {5, 1, 0}, {-1, 0, 0}, hit));  // metade da altura: raio 0.5
    CHECK_NEAR(hit.point.x, 0.5);
    checkUv(hit, 0.0, 0.5);
    CHECK(cast(cone, {0, 1.5, -5}, {0, 0, 1}, hit));
    checkUv(hit, 0.25, 0.75);
    CHECK(cast(cone, {0, 5, 0}, {0, -1, 0}, hit));  // apice
    CHECK_NEAR(hit.v, 1.0);
    CHECK(cast(cone, {0, -5, 0}, {0, 1, 0}, hit));  // centro da base
    checkUv(hit, 0.5, 0.5);
    CHECK(cast(cone, {0.5, -5, 0}, {0, 1, 0}, hit));
    checkUv(hit, 0.75, 0.5);
    CHECK(cast(cone, {0, -5, 0.5}, {0, 1, 0}, hit));
    checkUv(hit, 0.5, 0.75);
}

// Cone inclinado: mesmo UV no referencial local, inclusive na base.
void tiltedConeUvInLocalFrame() {
    const Vec3 base(2, 1, 2);
    const Vec3 a = normalize(Vec3(1, 1, 0));
    const double radius = 1, height = 2;
    const Cone cone(base, a, radius, height);
    const AxisFrame f = axisFrame(a);
    const double kTwoPi = 6.283185307179586;
    for (double fu : {0.0, 0.3, 0.5, 0.8}) {
        const double theta = fu * kTwoPi;
        const Vec3 n = f.r * std::cos(theta) + f.b * std::sin(theta);
        for (double fv : {0.05, 0.4, 0.75}) {
            HitRecord hit;
            const Vec3 p = base + a * (fv * height) + n * (radius * (1 - fv));
            CHECK(cast(cone, p + n * 5, -n, hit));
            checkVec3Near(hit.point, p);
            checkUv(hit, fu, fv);
        }
    }
    HitRecord hit;
    CHECK(cast(cone, base + f.b * 0.5 - a * 5, a, hit));
    checkUv(hit, 0.5, 0.25);
}

// Cone espelhado por transform(): o eixo passa a ser -Y e o referencial
// acompanha (r = +X, b = +Z), entao o texto da lateral nao fica espelhado.
void mirroredConeUvFollowsItsAxis() {
    Cone cone({0, 0, 0}, 1, 2);
    cone.transform(translate(5, 5, 5) * scale(1, -1, 1) * scale(0.5));
    // Base em (5, 5, 5) com raio 0.5; apice em (5, 4, 5).
    HitRecord hit;
    CHECK(cast(cone, {5, 4.5, 10}, {0, 0, -1}, hit));  // metade da altura, lado +Z
    CHECK_NEAR(hit.point.z, 5.25);
    checkUv(hit, 0.25, 0.5);
    CHECK(cast(cone, {10, 5 - 1e-3, 5}, {-1, 0, 0}, hit));  // perto da base, lado +X
    CHECK((hit.u < 1e-6 || hit.u > 1 - 1e-6) && hit.v < 1e-2);
}

// Criterio #16: centro do quadrilatero tem u = v = 0.5; cantos tem os UV
// (0,0), (1,0), (1,1), (0,1) de a, b, c, d; dentro, interpolacao baricentrica.
void quadUvAtCenterCornersAndInside() {
    const TriangleMesh quad =
        TriangleMesh::quad({1, 1, 1}, {3, 1, 1}, {3, 2, 1}, {1, 2, 1});
    HitRecord hit;
    CHECK(cast(quad, {2, 1.5, 5}, {0, 0, -1}, hit));  // centro
    checkUv(hit, 0.5, 0.5);
    const Vec3 corners[4] = {{1, 1, 1}, {3, 1, 1}, {3, 2, 1}, {1, 2, 1}};
    const double cornerUv[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    for (int i = 0; i < 4; ++i) {
        CHECK(cast(quad, corners[i] + Vec3(0, 0, 5), {0, 0, -1}, hit));
        CHECK_NEAR(hit.u, cornerUv[i][0]);
        CHECK_NEAR(hit.v, cornerUv[i][1]);
    }
    CHECK(cast(quad, {2.5, 1.25, 5}, {0, 0, -1}, hit));  // triangulo a, b, c
    checkUv(hit, 0.75, 0.25);
    CHECK(cast(quad, {1.5, 1.9, -5}, {0, 0, 1}, hit));  // triangulo a, c, d, por tras
    checkUv(hit, 0.25, 0.9);
}

// Criterio #16: malha sem UV continua funcionando, com u = v = 0 mesmo se o
// registro vier preenchido por outra forma; quantidade errada de UV e rejeitada.
void meshWithoutUvStillWorks() {
    const TriangleMesh mesh({{0, 0, 0}, {1, 0, 0}, {0, 1, 0}}, {{0, 1, 2}});
    HitRecord hit;
    hit.u = 0.4;
    hit.v = 0.7;
    CHECK(cast(mesh, {0.25, 0.25, 5}, {0, 0, -1}, hit));
    CHECK_NEAR(hit.t, 5.0);
    checkUv(hit, 0.0, 0.0);
    CHECK(rejects([] {
        TriangleMesh({{0, 0, 0}, {1, 0, 0}, {0, 1, 0}}, {{0, 1, 2}},
                     std::vector<TriangleMesh::FaceUv>(2));
    }));
}

// Malha com UV proprio por canto de face.
void meshInterpolatesGivenFaceUv() {
    const TriangleMesh mesh({{0, 0, 0}, {2, 0, 0}, {0, 2, 0}}, {{0, 1, 2}},
                            {{{{0.2, 0.4}, {0.6, 0.4}, {0.2, 0.8}}}});
    HitRecord hit;
    CHECK(cast(mesh, {1, 0.5, 5}, {0, 0, -1}, hit));  // b1 = 0.5, b2 = 0.25
    checkUv(hit, 0.4, 0.5);
}

// Caixa: cada face recebe o quadrado de UV inteiro, sem espelhar visto de fora.
// Laterais com v para cima; topo com u para +X e v para -Z; fundo com u para +X
// e v para +Z.
void boxFacesHaveFullUvSquare() {
    const TriangleMesh box = TriangleMesh::box({0, 0, 0}, {1, 1, 1});
    const Vec3 directions[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
                                {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    HitRecord hit;
    for (const Vec3& direction : directions) {
        CHECK(cast(box, Vec3(0.5, 0.5, 0.5) + direction * 5, -direction, hit));
        checkUv(hit, 0.5, 0.5);
    }
    CHECK(cast(box, {0.25, 0.75, 5}, {0, 0, -1}, hit));  // +Z: direita = +X
    checkUv(hit, 0.25, 0.75);
    CHECK(cast(box, {0.25, 0.75, -5}, {0, 0, 1}, hit));  // -Z: direita = -X
    checkUv(hit, 0.75, 0.75);
    CHECK(cast(box, {5, 0.75, 0.25}, {-1, 0, 0}, hit));  // +X: direita = -Z
    checkUv(hit, 0.75, 0.75);
    CHECK(cast(box, {-5, 0.75, 0.25}, {1, 0, 0}, hit));  // -X: direita = +Z
    checkUv(hit, 0.25, 0.75);
    CHECK(cast(box, {0.25, 5, 0.25}, {0, -1, 0}, hit));  // topo
    checkUv(hit, 0.25, 0.75);
    CHECK(cast(box, {0.25, -5, 0.25}, {0, 1, 0}, hit));  // fundo
    checkUv(hit, 0.25, 0.25);
    CHECK(cast(box, {5, 0.0, 1.0}, {-1, 0, 0}, hit));  // canto inferior esquerdo de +X
    checkUv(hit, 0.0, 0.0);
}

// Espelho troca a ordem dos cantos de cada face; o UV acompanha o vertice.
void mirroredMeshKeepsUvOnVertices() {
    TriangleMesh quad = TriangleMesh::quad({0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0});
    quad.transform(scale(-1, 1, 1));  // b vai para (-1, 0, 0)
    HitRecord hit;
    CHECK(cast(quad, {-0.75, 0.25, 5}, {0, 0, -1}, hit));
    checkUv(hit, 0.75, 0.25);
    CHECK(cast(quad, {-0.25, 0.75, 5}, {0, 0, -1}, hit));
    checkUv(hit, 0.25, 0.75);

    TriangleMesh box = TriangleMesh::box({1, 1, 1}, {2, 2, 2});
    box.transform(translate(5, 0, 0) * scale(-1, 1, 1));  // x vai de 3 a 4
    // A antiga face +X (x = 2, u cresce para -Z) agora e a face x = 3, olhando -X.
    CHECK(cast(box, {0, 1.75, 1.25}, {1, 0, 0}, hit));
    checkVec3Near(hit.normal, {-1, 0, 0});
    checkUv(hit, 0.75, 0.75);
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
    sphereTranslatedAndScaled();
    cylinderRotatedAroundZHasXAxis();
    coneTransformKeepsShape();
    nonShapePreservingTransformsAreRejected();
    similarityScaleAcceptsShapePreservingTransforms();
    sphereUvAtPolesAndEquator();
    sphereUvFollowsLongitudeAndLatitude();
    sphereUvIsRelativeToCenter();
    axisFrameFollowsConvention();
    cylinderSideUv();
    cylinderCapUv();
    tiltedCylinderUvInLocalFrame();
    rotatedCylinderUvInLocalFrame();
    coneUv();
    tiltedConeUvInLocalFrame();
    mirroredConeUvFollowsItsAxis();
    quadUvAtCenterCornersAndInside();
    meshWithoutUvStillWorks();
    meshInterpolatesGivenFaceUv();
    boxFacesHaveFullUvSquare();
    mirroredMeshKeepsUvOnVertices();
    return 0;
}
