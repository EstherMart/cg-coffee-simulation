#pragma once
#include <cmath>
#include <stdexcept>

#include "math/Mat4.h"

// Fator de escala de uma semelhanca: matriz afim cuja parte linear L satisfaz
// L^T L = s^2 I com s > 0 (translacao, rotacao, espelho e escala uniforme).
// Sao as unicas transformacoes que levam esfera, cilindro e cone neles mesmos.
// Lanca std::invalid_argument para qualquer outra (cisalhamento, escala nao
// uniforme, projecao, matriz singular).
inline double similarityScale(const Mat4& m) {
    constexpr double kTolerance = 1e-9;
    if (m.m[3][0] != 0 || m.m[3][1] != 0 || m.m[3][2] != 0 || m.m[3][3] != 1) {
        throw std::invalid_argument("transformacao nao e afim");
    }
    const Vec3 columns[3] = {{m.m[0][0], m.m[1][0], m.m[2][0]},
                             {m.m[0][1], m.m[1][1], m.m[2][1]},
                             {m.m[0][2], m.m[1][2], m.m[2][2]}};
    const double s2 = dot(columns[0], columns[0]);
    if (!(s2 > 1e-12)) throw std::invalid_argument("transformacao singular");
    for (int i = 0; i < 3; ++i) {
        for (int j = i; j < 3; ++j) {
            const double expected = (i == j) ? s2 : 0.0;
            if (std::abs(dot(columns[i], columns[j]) - expected) > kTolerance * s2) {
                throw std::invalid_argument(
                    "transformacao nao preserva a forma (cisalhamento ou escala nao uniforme)");
            }
        }
    }
    return std::sqrt(s2);
}
