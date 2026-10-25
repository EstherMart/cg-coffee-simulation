#include <cmath>
#include <initializer_list>
#include <stdexcept>

#include "Check.h"
#include "geometry/Cone.h"
#include "geometry/Cylinder.h"
#include "geometry/Sphere.h"
#include "geometry/TriangleMesh.h"
#include "transform/Transform.h"

namespace {
void checkVec3Near(const Vec3& a, const Vec3& b) {
    CHECK_NEAR(a.x, b.x);
    CHECK_NEAR(a.y, b.y);
    CHECK_NEAR(a.z, b.z);
}

// Criterio #4: translacao move pontos e nao altera vetores.
void translateMovesPointsNotVectors() {
    const Mat4 t = translate(1, -2, 3);
    checkVec3Near(t.applyToPoint({4, 5, 6}), {5, 3, 9});
    checkVec3Near(t.applyToVector({4, 5, 6}), {4, 5, 6});
    checkVec3Near(translate(Vec3(1, -2, 3)).applyToPoint({0, 0, 0}), {1, -2, 3});
}

// Criterio #4: escala multiplica cada coordenada pelo fator correspondente.
void scaleMultipliesEachCoordinate() {
    const Mat4 s = scale(2, 3, -0.5);
    checkVec3Near(s.applyToPoint({1, 2, 4}), {2, 6, -2});
    checkVec3Near(s.applyToVector({1, 2, 4}), {2, 6, -2});
    checkVec3Near(scale(3).applyToPoint({1, -1, 2}), {3, -3, 6});
}

// Criterio #4: translate * scale aplica primeiro a escala.
void translateTimesScaleScalesFirst() {
    const Mat4 m = translate(10, 0, 0) * scale(2, 2, 2);
    checkVec3Near(m.applyToPoint({1, 1, 1}), {12, 2, 2});  // (1*2 + 10, 1*2, 1*2)
    // Na ordem oposta a translacao tambem seria escalada: (1 + 10) * 2 = 22.
    checkVec3Near((scale(2, 2, 2) * translate(10, 0, 0)).applyToPoint({1, 1, 1}), {22, 2, 2});
}

void checkMat4Near(const Mat4& a, const Mat4& b) {
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) CHECK_NEAR(a.m[i][j], b.m[i][j]);
    }
}

// Criterio #5: rotateZ(90) leva (1, 0, 0) em (0, 1, 0); analogos para x e y
// (regra da mao direita: x -> y -> z -> x).
void quarterTurnsMapAxes() {
    checkVec3Near(rotateZ(90).applyToVector({1, 0, 0}), {0, 1, 0});
    checkVec3Near(rotateX(90).applyToVector({0, 1, 0}), {0, 0, 1});
    checkVec3Near(rotateY(90).applyToVector({0, 0, 1}), {1, 0, 0});
    checkVec3Near(rotateZ(-90).applyToVector({1, 0, 0}), {0, -1, 0});
    checkVec3Near(rotateX(180).applyToPoint({0, 1, 0}), {0, -1, 0});
    // O eixo da rotacao fica parado.
    checkVec3Near(rotateY(37).applyToVector({0, 2, 0}), {0, 2, 0});
}

// Criterio #5: rotacao preserva comprimento de vetores.
void rotationPreservesLength() {
    const Vec3 v(1, -2, 3);
    for (double angle : {17.0, 45.0, 123.0, -250.0}) {
        CHECK_NEAR(length(rotateX(angle).applyToVector(v)), length(v));
        CHECK_NEAR(length(rotateY(angle).applyToVector(v)), length(v));
        CHECK_NEAR(length(rotateZ(angle).applyToVector(v)), length(v));
    }
    CHECK_NEAR((rotateX(30) * rotateY(60) * rotateZ(-45)).determinant(), 1.0);
}

// Criterio #5: rotateY(a) * rotateY(-a) == I.
void oppositeRotationsCancel() {
    for (double angle : {30.0, 90.0, 211.5}) {
        checkMat4Near(rotateY(angle) * rotateY(-angle), Mat4::identity());
        checkMat4Near(rotateX(angle) * rotateX(-angle), Mat4::identity());
        checkMat4Near(rotateZ(angle) * rotateZ(-angle), Mat4::identity());
        checkMat4Near(rotateY(-angle), rotateY(angle).inverse());
    }
}
// Criterio #11: rotacao em torno de (0, 0, 1) da o mesmo que rotateZ; idem x e y,
// inclusive com o eixo sem normalizar.
void rotateAroundCoordinateAxesMatchesRotateXYZ() {
    for (double angle : {0.0, 30.0, 90.0, -137.0, 400.0}) {
        checkMat4Near(rotateAround({0, 0, 1}, angle), rotateZ(angle));
        checkMat4Near(rotateAround({1, 0, 0}, angle), rotateX(angle));
        checkMat4Near(rotateAround({0, 1, 0}, angle), rotateY(angle));
        checkMat4Near(rotateAround({0, 0, 3}, angle), rotateZ(angle));
    }
}

// Criterio #11: 120 graus em torno de (1, 1, 1) leva x em y, y em z e z em x.
void rotateAroundDiagonalCyclesAxes() {
    const Mat4 r = rotateAround({1, 1, 1}, 120);
    checkVec3Near(r.applyToVector({1, 0, 0}), {0, 1, 0});
    checkVec3Near(r.applyToVector({0, 1, 0}), {0, 0, 1});
    checkVec3Near(r.applyToVector({0, 0, 1}), {1, 0, 0});
    checkVec3Near(r.applyToPoint({2, 3, 4}), {4, 2, 3});
}

// Criterio #11: pontos sobre o eixo nao se movem (eixo pela origem e por um pivo).
void rotateAroundKeepsPointsOnAxis() {
    const Vec3 axis(1, 2, -1);
    const Vec3 pivot(3, 1, 2);
    for (double angle : {45.0, 180.0, -73.0}) {
        const Mat4 throughOrigin = rotateAround(axis, angle);
        const Mat4 throughPivot = rotateAround(axis, angle, pivot);
        for (double t : {-2.0, 0.0, 0.5, 3.0}) {
            checkVec3Near(throughOrigin.applyToPoint(axis * t), axis * t);
            checkVec3Near(throughPivot.applyToPoint(pivot + axis * t), pivot + axis * t);
        }
    }
}

// Eixo por um pivo: gira em torno do pivo (translada, gira, volta), nao da origem.
void rotateAroundPivotRotatesAroundPivot() {
    const Mat4 r = rotateAround({0, 0, 1}, 90, {1, 1, 0});
    checkVec3Near(r.applyToPoint({2, 1, 5}), {1, 2, 5});
    checkVec3Near(r.applyToVector({1, 0, 0}), {0, 1, 0});  // vetor ignora o pivo
    checkMat4Near(rotateAround({0, 1, 0}, 35, {4, -2, 7}),
                  translate(4, -2, 7) * rotateY(35) * translate(-4, 2, -7));
}

// Rotacao em eixo arbitrario preserva comprimento e se desfaz com o angulo oposto.
void rotateAroundPreservesLengthAndInverts() {
    const Vec3 v(1, -2, 3);
    const Vec3 axis(-0.5, 2, 1.5);
    const Vec3 pivot(2, 2, 2);
    for (double angle : {17.0, 120.0, -250.0}) {
        CHECK_NEAR(length(rotateAround(axis, angle).applyToVector(v)), length(v));
        CHECK_NEAR(rotateAround(axis, angle).determinant(), 1.0);
        checkMat4Near(rotateAround(axis, angle, pivot) * rotateAround(axis, -angle, pivot),
                      Mat4::identity());
    }
}

// Eixo nulo e tratado de forma explicita (excecao).
void rotateAroundZeroAxisThrows() {
    bool threw = false;
    try {
        (void)rotateAround({0, 0, 0}, 30, {1, 1, 1});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}
// Criterio #12: cisalhamento xy com fator 1 leva (0, 1, 0) em (1, 1, 0); cada
// shearAB desloca so a coordenada A, por k vezes a coordenada B.
void shearDisplacesOneCoordinateByAnother() {
    checkVec3Near(shearXY(1).applyToPoint({0, 1, 0}), {1, 1, 0});
    const Vec3 p(1, 2, 3);
    checkVec3Near(shearXY(2).applyToPoint(p), {1 + 2 * 2, 2, 3});
    checkVec3Near(shearXZ(2).applyToPoint(p), {1 + 2 * 3, 2, 3});
    checkVec3Near(shearYX(2).applyToPoint(p), {1, 2 + 2 * 1, 3});
    checkVec3Near(shearYZ(2).applyToPoint(p), {1, 2 + 2 * 3, 3});
    checkVec3Near(shearZX(2).applyToPoint(p), {1, 2, 3 + 2 * 1});
    checkVec3Near(shearZY(-0.5).applyToPoint(p), {1, 2, 3 - 0.5 * 2});
    // Parte linear: vetores sofrem o mesmo deslocamento.
    checkVec3Near(shearXY(1).applyToVector({0, 1, 0}), {1, 1, 0});
}

// Criterio #12: pontos no plano de referencia (B = 0 em shearAB) nao se movem.
void shearKeepsReferencePlaneFixed() {
    for (double k : {1.0, -2.5, 0.3}) {
        for (double a : {-1.0, 0.0, 2.0}) {
            for (double b : {-3.0, 0.5, 4.0}) {
                checkVec3Near(shearXY(k).applyToPoint({a, 0, b}), {a, 0, b});
                checkVec3Near(shearZY(k).applyToPoint({a, 0, b}), {a, 0, b});
                checkVec3Near(shearXZ(k).applyToPoint({a, b, 0}), {a, b, 0});
                checkVec3Near(shearYZ(k).applyToPoint({a, b, 0}), {a, b, 0});
                checkVec3Near(shearYX(k).applyToPoint({0, a, b}), {0, a, b});
                checkVec3Near(shearZX(k).applyToPoint({0, a, b}), {0, a, b});
            }
        }
    }
}

// Cisalhamento preserva volume e se desfaz com o fator oposto.
void shearPreservesVolumeAndInverts() {
    for (Mat4 (*shear)(double) : {shearXY, shearXZ, shearYX, shearYZ, shearZX, shearZY}) {
        CHECK_NEAR(shear(1.7).determinant(), 1.0);
        checkMat4Near(shear(1.7) * shear(-1.7), Mat4::identity());
        checkMat4Near(shear(0), Mat4::identity());
    }
}

bool castAt(const TriangleMesh& mesh, const Vec3& origin, const Vec3& direction, HitRecord& hit) {
    return mesh.intersect({origin, normalize(direction)}, 1e-4, 1e9, hit);
}

// Criterio #12: caixa cisalhada continua sendo atingida corretamente. Com
// shearXY(1) o cubo [0, 1]^3 vira um paralelepipedo: x vai de y ate y + 1.
void shearedBoxIsHitCorrectly() {
    TriangleMesh box = TriangleMesh::box({0, 0, 0}, {1, 1, 1});
    box.transform(shearXY(1));
    const double h = std::sqrt(0.5);
    HitRecord hit;
    // Topo (y = 1) agora em x de 1 a 2: fora do cubo original.
    CHECK(castAt(box, {1.5, 5, 0.5}, {0, -1, 0}, hit));
    CHECK_NEAR(hit.t, 4.0);
    checkVec3Near(hit.normal, {0, 1, 0});
    // Face +X inclinada (x = 1 + y): em y = 0.5 fica em x = 1.5.
    CHECK(castAt(box, {5, 0.5, 0.5}, {-1, 0, 0}, hit));
    CHECK_NEAR(hit.t, 3.5);
    checkVec3Near(hit.normal, {h, -h, 0});
    // Face -X inclinada (x = y): descendo em x = 0.25, bate em y = 0.25.
    CHECK(castAt(box, {0.25, 5, 0.5}, {0, -1, 0}, hit));
    CHECK_NEAR(hit.point.y, 0.25);
    checkVec3Near(hit.normal, {-h, h, 0});
    // Faces z continuam onde estavam, com a mesma normal.
    CHECK(castAt(box, {1.2, 0.5, 5}, {0, 0, -1}, hit));
    CHECK_NEAR(hit.t, 4.0);
    checkVec3Near(hit.normal, {0, 0, 1});
    // Canto que o cisalhamento esvaziou: o cubo original seria atingido aqui.
    CHECK(!castAt(box, {0.1, 0.9, 5}, {0, 0, -1}, hit));
}
// Criterio #13: espelhar duas vezes volta ao original (normal sem normalizar).
void mirrorTwiceIsIdentity() {
    const Vec3 planes[3][2] = {{{0, 0, 0}, {1, 0, 0}}, {{3, 1, 2}, {1, 2, -2}}, {{-1, 4, 0}, {0, 0, 5}}};
    for (const auto& plane : planes) {
        const Mat4 m = mirror(plane[0], plane[1]);
        checkMat4Near(m * m, Mat4::identity());
    }
}

// Criterio #13: pontos sobre o plano nao se movem; os de fora vao para o lado
// oposto, a mesma distancia.
void mirrorKeepsPointsOnPlane() {
    const Vec3 point(3, 1, 2);
    const Vec3 normal(1, 2, -2);  // comprimento 3
    const Vec3 u(2, -1, 0), w(2, 2, 3);  // perpendiculares a normal
    const Mat4 m = mirror(point, normal);
    for (double a : {-2.0, 0.0, 1.5}) {
        for (double b : {-1.0, 0.0, 3.0}) {
            const Vec3 onPlane = point + u * a + w * b;
            checkVec3Near(m.applyToPoint(onPlane), onPlane);
            checkVec3Near(m.applyToPoint(onPlane + normal * 0.7), onPlane - normal * 0.7);
        }
    }
}

// Criterio #13: determinante da matriz de espelho e -1.
void mirrorDeterminantIsMinusOne() {
    CHECK_NEAR(mirror({0, 0, 0}, {1, 0, 0}).determinant(), -1.0);
    CHECK_NEAR(mirror({3, 1, 2}, {1, 2, -2}).determinant(), -1.0);
    CHECK_NEAR(mirror({-1, 4, 0}, {0.1, -0.3, 5}).determinant(), -1.0);
}

// Casos conhecidos: plano x = 0 e scale(-1, 1, 1); plano x = 2 leva x em 4 - x;
// plano x = y troca x e y. Vetores ignoram o ponto do plano.
void mirrorKnownPlanes() {
    checkMat4Near(mirror({0, 5, -3}, {2, 0, 0}), scale(-1, 1, 1));
    const Mat4 atTwo = mirror({2, 0, 0}, {1, 0, 0});
    checkVec3Near(atTwo.applyToPoint({3, 1, 1}), {1, 1, 1});
    checkVec3Near(atTwo.applyToVector({3, 1, 1}), {-3, 1, 1});
    const Mat4 diagonal = mirror({1, 1, 0}, {1, -1, 0});
    checkVec3Near(diagonal.applyToPoint({1, 4, 7}), {4, 1, 7});
}

// Normal nula e tratada de forma explicita (excecao).
void mirrorZeroNormalThrows() {
    bool threw = false;
    try {
        (void)mirror({1, 1, 1}, {0, 0, 0});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

// Criterio #13 (tarefa): malha espelhada em um plano inclinado continua com a
// normal de cada face para fora. Cada face d da caixa vira m * d.
void mirroredMeshKeepsOutwardNormals() {
    const Mat4 m = mirror({3, 3, 0}, {1, 1, 0});  // plano x + y = 6
    TriangleMesh box = TriangleMesh::box({1, 1, 1}, {2, 2, 2});
    box.transform(m);
    const Vec3 center = m.applyToPoint({1.5, 1.5, 1.5});
    checkVec3Near(center, {4.5, 4.5, 1.5});
    const Vec3 directions[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
                                {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (const Vec3& d : directions) {
        const Vec3 outward = m.applyToVector(d);
        HitRecord hit;
        CHECK(castAt(box, center + outward * 5, -outward, hit));
        CHECK_NEAR(hit.t, 4.5);
        checkVec3Near(hit.normal, outward);
    }
}

// Espelho e rigido: esfera, cilindro e cone aceitam e vao para o lugar esperado.
void mirrorIsAcceptedByQuadrics() {
    const Mat4 wall = mirror({3, 0, 0}, {1, 0, 0});  // plano vertical x = 3
    Sphere sphere({1, 2, 3}, 0.5);
    sphere.transform(wall);
    const AABB s = sphere.bounds();
    checkVec3Near(s.min, {4.5, 1.5, 2.5});
    checkVec3Near(s.max, {5.5, 2.5, 3.5});

    Cylinder cylinder({1, 1, 1}, 0.5, 2);  // eixo y: continua vertical
    cylinder.transform(wall);
    checkVec3Near(cylinder.bounds().min, {4.5, 1, 0.5});
    checkVec3Near(cylinder.bounds().max, {5.5, 3, 1.5});
    HitRecord hit;
    CHECK(cylinder.intersect({{5, 2, 5}, {0, 0, -1}}, 1e-4, 1e9, hit));
    CHECK_NEAR(hit.t, 3.5);
    checkVec3Near(hit.normal, {0, 0, 1});

    // Plano x = y: o eixo y do cone vira o eixo x.
    Cone cone({1, 0, 0}, 0.5, 2);
    cone.transform(mirror({0, 0, 0}, {1, -1, 0}));
    checkVec3Near(cone.bounds().min, {0, 0.5, -0.5});
    checkVec3Near(cone.bounds().max, {2, 1.5, 0.5});
}
}  // namespace

int main() {
    translateMovesPointsNotVectors();
    scaleMultipliesEachCoordinate();
    translateTimesScaleScalesFirst();
    quarterTurnsMapAxes();
    rotationPreservesLength();
    oppositeRotationsCancel();
    rotateAroundCoordinateAxesMatchesRotateXYZ();
    rotateAroundDiagonalCyclesAxes();
    rotateAroundKeepsPointsOnAxis();
    rotateAroundPivotRotatesAroundPivot();
    rotateAroundPreservesLengthAndInverts();
    rotateAroundZeroAxisThrows();
    shearDisplacesOneCoordinateByAnother();
    shearKeepsReferencePlaneFixed();
    shearPreservesVolumeAndInverts();
    shearedBoxIsHitCorrectly();
    mirrorTwiceIsIdentity();
    mirrorKeepsPointsOnPlane();
    mirrorDeterminantIsMinusOne();
    mirrorKnownPlanes();
    mirrorZeroNormalThrows();
    mirroredMeshKeepsOutwardNormals();
    mirrorIsAcceptedByQuadrics();
    return 0;
}
