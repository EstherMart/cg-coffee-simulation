#include <initializer_list>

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
}  // namespace

int main() {
    translateMovesPointsNotVectors();
    scaleMultipliesEachCoordinate();
    translateTimesScaleScalesFirst();
    quarterTurnsMapAxes();
    rotationPreservesLength();
    oppositeRotationsCancel();
    return 0;
}
