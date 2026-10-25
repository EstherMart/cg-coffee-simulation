#include <stdexcept>

#include "Check.h"
#include "math/Mat4.h"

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
    return 0;
}
