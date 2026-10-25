#include <initializer_list>
#include <stdexcept>

#include "Check.h"
#include "math/Mat4.h"
#include "math/Quaternion.h"

namespace {
// Matrizes de exemplo sem estrutura especial (nao singulares).
Mat4 sampleA() {
    Mat4 a;
    const double values[4][4] = {{2, -1, 0, 3}, {1, 4, -2, -1}, {0, 5, 1, 2}, {-3, 0, 2, 1}};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) a.m[i][j] = values[i][j];
    }
    return a;
}

Mat4 sampleB() {
    Mat4 b;
    const double values[4][4] = {{1, 2, -1, 0}, {0, -3, 4, 2}, {5, 1, 0, -2}, {1, 0, 3, 1}};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) b.m[i][j] = values[i][j];
    }
    return b;
}

void checkVec3Near(const Vec3& a, const Vec3& b) {
    CHECK_NEAR(a.x, b.x);
    CHECK_NEAR(a.y, b.y);
    CHECK_NEAR(a.z, b.z);
}

void checkVec4Near(const Vec4& a, const Vec4& b) {
    CHECK_NEAR(a.x, b.x);
    CHECK_NEAR(a.y, b.y);
    CHECK_NEAR(a.z, b.z);
    CHECK_NEAR(a.w, b.w);
}

void vec4PointAndVector() {
    const Vec4 p = Vec4::point({1, 2, 3});
    const Vec4 v = Vec4::vector({1, 2, 3});
    CHECK_NEAR(p.w, 1.0);
    CHECK_NEAR(v.w, 0.0);
    checkVec3Near(p.xyz(), {1, 2, 3});
    checkVec3Near(v.xyz(), {1, 2, 3});
}

// Criterio #2: identidade nao altera pontos nem vetores.
void identityKeepsPointsAndVectors() {
    const Mat4 i = Mat4::identity();
    checkVec3Near(i.applyToPoint({1.5, -2, 7}), {1.5, -2, 7});
    checkVec3Near(i.applyToVector({-3, 0.25, 4}), {-3, 0.25, 4});
    checkVec4Near(i * Vec4(1, 2, 3, 4), Vec4(1, 2, 3, 4));
}

// Criterio #2: (A * B) * p == A * (B * p).
void productIsAssociative() {
    const Mat4 a = sampleA();
    const Mat4 b = sampleB();
    const Vec4 p(1, -2, 3, 1);
    checkVec4Near((a * b) * p, a * (b * p));
    const Vec4 v(0.5, 4, -1, 0);
    checkVec4Near((a * b) * v, a * (b * v));
}

// Criterio #2: matriz com translacao move ponto e nao move vetor.
void translationMovesPointNotVector() {
    Mat4 t = Mat4::identity();
    t.m[0][3] = 2;
    t.m[1][3] = -1;
    t.m[2][3] = 5;
    checkVec3Near(t.applyToPoint({1, 1, 1}), {3, 0, 6});
    checkVec3Near(t.applyToVector({1, 1, 1}), {1, 1, 1});
}

void checkMat4Near(const Mat4& a, const Mat4& b) {
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) CHECK_NEAR(a.m[i][j], b.m[i][j]);
    }
}

Mat4 diagonal(double sx, double sy, double sz) {
    Mat4 s = Mat4::identity();
    s.m[0][0] = sx;
    s.m[1][1] = sy;
    s.m[2][2] = sz;
    return s;
}

// Criterio #3: M * M^-1 == I (e M^-1 * M == I) para matrizes nao singulares.
void inverseTimesMatrixIsIdentity() {
    const Mat4 a = sampleA();
    checkMat4Near(a * a.inverse(), Mat4::identity());
    checkMat4Near(a.inverse() * a, Mat4::identity());
    const Mat4 b = sampleB();
    checkMat4Near(b * b.inverse(), Mat4::identity());
    const Mat4 s = diagonal(2, -0.5, 4);
    checkMat4Near(s * s.inverse(), Mat4::identity());
}

// Criterio #3: det(I) == 1 e det(escala) == sx * sy * sz.
void determinantOfIdentityAndScale() {
    CHECK_NEAR(Mat4::identity().determinant(), 1.0);
    CHECK_NEAR(diagonal(2, 3, 4).determinant(), 24.0);
    CHECK_NEAR(diagonal(2, -3, 0.5).determinant(), -3.0);  // espelho: det < 0
    CHECK_NEAR(sampleA().determinant(), 78.0);  // conferido por expansao em cofatores
    CHECK_NEAR((sampleA() * sampleB()).determinant(),
               sampleA().determinant() * sampleB().determinant());
}

// Criterio #3: transposta da transposta e a propria matriz.
void transposeTwiceIsOriginal() {
    const Mat4 a = sampleA();
    checkMat4Near(a.transpose().transpose(), a);
    CHECK_NEAR(a.transpose().m[0][3], a.m[3][0]);
    CHECK_NEAR(a.transpose().m[2][1], a.m[1][2]);
}

// Criterio #3: matriz singular e tratada de forma explicita (excecao).
void singularInverseThrows() {
    bool threw = false;
    try {
        (void)diagonal(1, 0, 1).inverse();
    } catch (const std::domain_error&) {
        threw = true;
    }
    CHECK(threw);
    CHECK_NEAR(Mat4().determinant(), 0.0);
}
// Issue #11: quaternio de eixo + angulo e unitario e o padrao e a identidade.
void quaternionFromAxisAngleIsUnit() {
    checkVec3Near(Quaternion().rotate({1, -2, 3}), {1, -2, 3});
    const Quaternion q = Quaternion::fromAxisAngle({0, 0, 5}, 90);  // eixo sem normalizar
    CHECK_NEAR(q.norm(), 1.0);
    CHECK_NEAR(q.w, std::cos(Quaternion::kPi / 4));
    checkVec3Near(q.vec(), {0, 0, std::sin(Quaternion::kPi / 4)});
}

// Issue #11 (criterios 1 e 2 no nivel do quaternio): 90 graus em z leva x em y;
// 120 graus em (1, 1, 1) leva x em y, y em z e z em x.
void quaternionRotatesVectors() {
    const Quaternion qz = Quaternion::fromAxisAngle({0, 0, 1}, 90);
    checkVec3Near(qz.rotate({1, 0, 0}), {0, 1, 0});
    checkVec3Near(qz.rotate({0, 1, 0}), {-1, 0, 0});
    const Quaternion q = Quaternion::fromAxisAngle({1, 1, 1}, 120);
    checkVec3Near(q.rotate({1, 0, 0}), {0, 1, 0});
    checkVec3Near(q.rotate({0, 1, 0}), {0, 0, 1});
    checkVec3Near(q.rotate({0, 0, 1}), {1, 0, 0});
}

// Issue #11 (criterio 3 no nivel do quaternio): vetor na direcao do eixo nao muda.
void quaternionKeepsAxis() {
    const Vec3 axis(2, -1, 3);
    for (double angle : {33.0, 90.0, -170.0}) {
        checkVec3Near(Quaternion::fromAxisAngle(axis, angle).rotate(axis * 0.7), axis * 0.7);
    }
}

// Conjugado desfaz a rotacao; q * conj(q) e a identidade.
void quaternionConjugateUndoesRotation() {
    const Quaternion q = Quaternion::fromAxisAngle({1, 2, -0.5}, 73);
    const Vec3 v(0.3, -4, 2);
    checkVec3Near(q.conjugate().rotate(q.rotate(v)), v);
    const Quaternion id = q * q.conjugate();
    CHECK_NEAR(id.w, 1.0);
    checkVec3Near(id.vec(), {0, 0, 0});
    // O conjugado gira para o lado oposto: -90 graus em z leva x em -y.
    checkVec3Near(Quaternion::fromAxisAngle({0, 0, 1}, 90).conjugate().rotate({1, 0, 0}),
                  {0, -1, 0});
}

// Produto compoe rotacoes: (p * q) aplica primeiro q e depois p.
void quaternionProductComposes() {
    const Quaternion p = Quaternion::fromAxisAngle({0, 1, 0}, 40);
    const Quaternion q = Quaternion::fromAxisAngle({1, 0, 1}, -65);
    const Vec3 v(1, 2, 3);
    checkVec3Near((p * q).rotate(v), p.rotate(q.rotate(v)));
    const Quaternion half = Quaternion::fromAxisAngle({0, 0, 1}, 45);
    checkVec3Near((half * half).rotate({1, 0, 0}), {0, 1, 0});
}

// Rotacao preserva comprimento, e a matriz do quaternio faz o mesmo que rotate().
void quaternionMatrixMatchesRotate() {
    const Vec3 v(1, -2, 3);
    for (double angle : {17.0, 120.0, -250.0}) {
        const Quaternion q = Quaternion::fromAxisAngle({-1, 4, 2}, angle);
        CHECK_NEAR(length(q.rotate(v)), length(v));
        checkVec3Near(q.toMat4().applyToVector(v), q.rotate(v));
        checkVec3Near(q.toMat4().applyToPoint(v), q.rotate(v));  // sem translacao
        CHECK_NEAR(q.toMat4().determinant(), 1.0);
    }
}

// Eixo nulo e tratado de forma explicita (excecao).
void quaternionZeroAxisThrows() {
    bool threw = false;
    try {
        (void)Quaternion::fromAxisAngle({0, 0, 0}, 30);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}
}  // namespace

int main() {
    vec4PointAndVector();
    identityKeepsPointsAndVectors();
    productIsAssociative();
    translationMovesPointNotVector();
    inverseTimesMatrixIsIdentity();
    determinantOfIdentityAndScale();
    transposeTwiceIsOriginal();
    singularInverseThrows();
    quaternionFromAxisAngleIsUnit();
    quaternionRotatesVectors();
    quaternionKeepsAxis();
    quaternionConjugateUndoesRotation();
    quaternionProductComposes();
    quaternionMatrixMatchesRotate();
    quaternionZeroAxisThrows();
    return 0;
}
