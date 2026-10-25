#include "math/Mat4.h"

#include <cmath>
#include <stdexcept>
#include <utility>

namespace {
// Indice da linha (a partir de col) com o maior |valor| na coluna col.
int pivotRow(const Mat4& a, int col) {
    int pivot = col;
    for (int row = col + 1; row < 4; ++row) {
        if (std::abs(a.m[row][col]) > std::abs(a.m[pivot][col])) pivot = row;
    }
    return pivot;
}
}  // namespace

Mat4 Mat4::transpose() const {
    Mat4 r;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) r.m[i][j] = m[j][i];
    }
    return r;
}

// Eliminacao de Gauss com pivoteamento parcial: det = produto dos pivos,
// com o sinal trocado a cada troca de linhas.
double Mat4::determinant() const {
    Mat4 a = *this;
    double det = 1.0;
    for (int col = 0; col < 4; ++col) {
        const int pivot = pivotRow(a, col);
        if (a.m[pivot][col] == 0.0) return 0.0;
        if (pivot != col) {
            std::swap(a.m[pivot], a.m[col]);
            det = -det;
        }
        det *= a.m[col][col];
        for (int row = col + 1; row < 4; ++row) {
            const double factor = a.m[row][col] / a.m[col][col];
            for (int k = col; k < 4; ++k) a.m[row][k] -= factor * a.m[col][k];
        }
    }
    return det;
}

// Gauss-Jordan com pivoteamento parcial sobre [A | I].
Mat4 Mat4::inverse() const {
    if (std::abs(determinant()) < kSingularEpsilon) {
        throw std::domain_error("Mat4::inverse: matriz singular");
    }
    Mat4 a = *this;
    Mat4 inv = identity();
    for (int col = 0; col < 4; ++col) {
        const int pivot = pivotRow(a, col);
        std::swap(a.m[pivot], a.m[col]);
        std::swap(inv.m[pivot], inv.m[col]);
        const double diag = a.m[col][col];
        for (int k = 0; k < 4; ++k) {
            a.m[col][k] /= diag;
            inv.m[col][k] /= diag;
        }
        for (int row = 0; row < 4; ++row) {
            if (row == col) continue;
            const double factor = a.m[row][col];
            for (int k = 0; k < 4; ++k) {
                a.m[row][k] -= factor * a.m[col][k];
                inv.m[row][k] -= factor * inv.m[col][k];
            }
        }
    }
    return inv;
}
