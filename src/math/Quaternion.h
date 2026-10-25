#pragma once
#include <cmath>
#include <stdexcept>

#include "math/Mat4.h"
#include "math/Vec3.h"

// Quaternio q = w + x i + y j + z k, usado para rotacao em eixo arbitrario (1.4.2).
// Rotacao de theta em torno do eixo unitario u: q = (cos(theta/2), sin(theta/2) u).
// Regra da mao direita, como em rotateX/Y/Z: angulo positivo gira no sentido
// anti-horario visto do lado positivo do eixo.
struct Quaternion {
    double w = 1, x = 0, y = 0, z = 0;  // padrao: identidade (sem rotacao)

    Quaternion() = default;
    Quaternion(double w, double x, double y, double z) : w(w), x(x), y(y), z(z) {}

    // Eixo em qualquer comprimento (e normalizado aqui), angulo em graus.
    // Lanca std::invalid_argument se o eixo for nulo.
    static Quaternion fromAxisAngle(const Vec3& axis, double degrees) {
        const double len = length(axis);
        if (len < kMinAxisLength) throw std::invalid_argument("eixo de rotacao nulo");
        const double half = degrees * kPi / 360.0;  // (graus -> radianos) / 2
        const Vec3 u = axis * (std::sin(half) / len);
        return {std::cos(half), u.x, u.y, u.z};
    }

    Vec3 vec() const { return {x, y, z}; }
    double norm() const { return std::sqrt(w * w + x * x + y * y + z * z); }

    // Produto de Hamilton: (p * q) aplica primeiro q e depois p.
    Quaternion operator*(const Quaternion& o) const {
        return {w * o.w - x * o.x - y * o.y - z * o.z,
                w * o.x + x * o.w + y * o.z - z * o.y,
                w * o.y - x * o.z + y * o.w + z * o.x,
                w * o.z + x * o.y - y * o.x + z * o.w};
    }

    // Para quaternio unitario, o conjugado e a inversa (rotacao oposta).
    Quaternion conjugate() const { return {w, -x, -y, -z}; }

    // v' = q * (0, v) * q^-1 (q unitario).
    Vec3 rotate(const Vec3& v) const {
        return (*this * Quaternion(0, v.x, v.y, v.z) * conjugate()).vec();
    }

    // Matriz de rotacao equivalente (q unitario), sem translacao.
    Mat4 toMat4() const {
        Mat4 r = Mat4::identity();
        r.m[0][0] = 1 - 2 * (y * y + z * z);
        r.m[0][1] = 2 * (x * y - w * z);
        r.m[0][2] = 2 * (x * z + w * y);
        r.m[1][0] = 2 * (x * y + w * z);
        r.m[1][1] = 1 - 2 * (x * x + z * z);
        r.m[1][2] = 2 * (y * z - w * x);
        r.m[2][0] = 2 * (x * z - w * y);
        r.m[2][1] = 2 * (y * z + w * x);
        r.m[2][2] = 1 - 2 * (x * x + y * y);
        return r;
    }

    static constexpr double kPi = 3.14159265358979323846;
    static constexpr double kMinAxisLength = 1e-12;
};
