#include <initializer_list>
#include <stdexcept>

#include "Check.h"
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
    return 0;
}
