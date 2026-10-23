#pragma once
#include "math/Vec3.h"

// Coeficientes do modelo de Phong.
struct Material {
    Color ka;          // ambiente
    Color kd;          // difusa
    Color ks;          // especular
    double shininess;  // brilho especular
};
