#pragma once
#include "geometry/Ray.h"

// Resultado de uma interseção raio-forma.
struct HitRecord {
    double t = 0;
    Vec3 point;
    Vec3 normal;  // unitaria, apontando para fora da forma
    double u = 0;  // coordenadas de textura em [0, 1]; ficam 0 se a forma nao calcula UV
    double v = 0;

    // Guarda a interseção se t estiver em [tMin, tMax). Retorna true se aceitou.
    // Zera u e v: a forma que aceitou preenche os seus depois, se tiver.
    bool accept(const Ray& ray, double t, const Vec3& outwardNormal, double tMin, double tMax) {
        if (t < tMin || t >= tMax) return false;
        this->t = t;
        point = ray.at(t);
        normal = outwardNormal;
        u = 0;
        v = 0;
        return true;
    }
};
