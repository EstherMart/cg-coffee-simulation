#pragma once
#include "math/Vec3.h"

// Fonte luminosa pontual.
struct PointLight {
    Vec3 position;
    Color intensity;
};
