#pragma once
#include "math/Vec3.h"
#include "math/Vec4.h"

// Matriz 4x4 em coordenadas homogeneas, m[linha][coluna].
// Convencao: vetores-coluna (M * p) e composicao da direita para a esquerda:
// em T * R * S a escala S e aplicada primeiro.
struct Mat4 {
    double m[4][4] = {};  // comeca zerada; use identity() para a identidade

    static Mat4 identity() {
        Mat4 r;
        for (int i = 0; i < 4; ++i) r.m[i][i] = 1.0;
        return r;
    }

    Mat4 operator*(const Mat4& o) const {
        Mat4 r;
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 4; ++j) {
                for (int k = 0; k < 4; ++k) r.m[i][j] += m[i][k] * o.m[k][j];
            }
        }
        return r;
    }

    Vec4 operator*(const Vec4& v) const {
        return {m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3] * v.w,
                m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3] * v.w,
                m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3] * v.w,
                m[3][0] * v.x + m[3][1] * v.y + m[3][2] * v.z + m[3][3] * v.w};
    }

    // Ponto (w = 1): sofre translacao. Vetor (w = 0): so a parte linear.
    Vec3 applyToPoint(const Vec3& p) const { return (*this * Vec4::point(p)).xyz(); }
    Vec3 applyToVector(const Vec3& v) const { return (*this * Vec4::vector(v)).xyz(); }

    Mat4 transpose() const;
    double determinant() const;
    // Lanca std::domain_error se a matriz for singular (|det| < kSingularEpsilon).
    Mat4 inverse() const;

    static constexpr double kSingularEpsilon = 1e-12;
};
