#include "transform/Transform.h"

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
