#pragma once
#include "geometry/AABB.h"
#include "geometry/HitRecord.h"
#include "geometry/Ray.h"

// Interface comum a todas as formas que um raio pode atingir.
class Shape {
public:
    virtual ~Shape() = default;

    // Se houver interseção com t em [tMin, tMax), preenche `hit` e retorna true.
    virtual bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const = 0;

    // Menor caixa alinhada aos eixos que contem a forma inteira.
    virtual AABB bounds() const = 0;
};
