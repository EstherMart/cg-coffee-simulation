#pragma once
#include "geometry/Ray.h"

// Resultado de uma interseção raio-forma.
struct HitRecord {
    double t = 0;
    Vec3 point;
    Vec3 normal;  // unitaria, apontando para fora da forma

    // Guarda a interseção se t estiver em [tMin, tMax). Retorna true se aceitou.
    bool accept(const Ray& ray, double t, const Vec3& outwardNormal, double tMin, double tMax) {
        if (t < tMin || t >= tMax) return false;
        this->t = t;
        point = ray.at(t);
        normal = outwardNormal;
        return true;
    }
};
