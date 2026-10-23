#pragma once
#include "math/Vec3.h"

struct Ray {
    Vec3 origin;
    Vec3 direction;  // unitaria

    Vec3 at(double t) const { return origin + direction * t; }
};
