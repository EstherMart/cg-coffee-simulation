#include "transform/Transform.h"

#include <cmath>
#include <stdexcept>

#include "math/Quaternion.h"

Mat4 translate(double dx, double dy, double dz) {
    Mat4 t = Mat4::identity();
    t.m[0][3] = dx;
    t.m[1][3] = dy;
    t.m[2][3] = dz;
    return t;
}

Mat4 translate(const Vec3& offset) { return translate(offset.x, offset.y, offset.z); }

Mat4 scale(double sx, double sy, double sz) {
    Mat4 s = Mat4::identity();
    s.m[0][0] = sx;
    s.m[1][1] = sy;
    s.m[2][2] = sz;
    return s;
}

Mat4 scale(double s) { return scale(s, s, s); }

namespace {
constexpr double kPi = 3.14159265358979323846;

double toRadians(double degrees) { return degrees * kPi / 180.0; }
}  // namespace

Mat4 rotateX(double degrees) {
    const double c = std::cos(toRadians(degrees));
    const double s = std::sin(toRadians(degrees));
    Mat4 r = Mat4::identity();
    r.m[1][1] = c;
    r.m[1][2] = -s;
    r.m[2][1] = s;
    r.m[2][2] = c;
    return r;
}

Mat4 rotateY(double degrees) {
    const double c = std::cos(toRadians(degrees));
    const double s = std::sin(toRadians(degrees));
    Mat4 r = Mat4::identity();
    r.m[0][0] = c;
    r.m[0][2] = s;
    r.m[2][0] = -s;
    r.m[2][2] = c;
    return r;
}

Mat4 rotateZ(double degrees) {
    const double c = std::cos(toRadians(degrees));
    const double s = std::sin(toRadians(degrees));
    Mat4 r = Mat4::identity();
    r.m[0][0] = c;
    r.m[0][1] = -s;
    r.m[1][0] = s;
    r.m[1][1] = c;
    return r;
}

Mat4 rotateAround(const Vec3& axis, double degrees, const Vec3& pivot) {
    const Mat4 r = Quaternion::fromAxisAngle(axis, degrees).toMat4();
    return translate(pivot) * r * translate(-pivot);
}

namespace {
// Identidade com m[row][column] = k: a coordenada `row` desloca k * `column`.
Mat4 shearMatrix(int row, int column, double k) {
    Mat4 s = Mat4::identity();
    s.m[row][column] = k;
    return s;
}
}  // namespace

Mat4 shearXY(double k) { return shearMatrix(0, 1, k); }
Mat4 shearXZ(double k) { return shearMatrix(0, 2, k); }
Mat4 shearYX(double k) { return shearMatrix(1, 0, k); }
Mat4 shearYZ(double k) { return shearMatrix(1, 2, k); }
Mat4 shearZX(double k) { return shearMatrix(2, 0, k); }
Mat4 shearZY(double k) { return shearMatrix(2, 1, k); }

Mat4 mirror(const Vec3& point, const Vec3& normal) {
    const double len = length(normal);
    if (!(len > 1e-12)) throw std::invalid_argument("normal do plano de espelho nula");
    const Vec3 n = normal / len;
    // Householder I - 2 n n^T, aplicado com o plano levado para a origem.
    const double c[3] = {n.x, n.y, n.z};
    Mat4 h = Mat4::identity();
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) h.m[i][j] -= 2 * c[i] * c[j];
    }
    return translate(point) * h * translate(-point);
}
