#pragma once
#include <cmath>

// Resolve a*t^2 + b*t + c = 0. Escreve as raizes reais em ordem crescente
// em `roots` e retorna quantas existem (0, 1 ou 2).
inline int solveQuadratic(double a, double b, double c, double roots[2]) {
    constexpr double kEpsilon = 1e-12;
    if (std::abs(a) < kEpsilon) {
        if (std::abs(b) < kEpsilon) return 0;
        roots[0] = -c / b;
        return 1;
    }
    const double discriminant = b * b - 4 * a * c;
    if (discriminant < 0) return 0;
    const double root = std::sqrt(discriminant);
    const double t0 = (-b - root) / (2 * a);
    const double t1 = (-b + root) / (2 * a);
    roots[0] = std::fmin(t0, t1);
    roots[1] = std::fmax(t0, t1);
    return 2;
}
