#pragma once
#include <memory>

#include "geometry/AABB.h"
#include "geometry/HitRecord.h"
#include "geometry/Ray.h"
#include "math/Mat4.h"

// Interface comum a todas as formas que um raio pode atingir.
class Shape {
public:
    virtual ~Shape() = default;

    // Se houver interseção com t em [tMin, tMax), preenche `hit` e retorna true.
    virtual bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const = 0;

    // Menor caixa alinhada aos eixos que contem a forma inteira.
    virtual AABB bounds() const = 0;

    // Aplica a matriz de transformacao na forma. Chame so se canTransform(m).
    virtual void transform(const Mat4& m) = 0;

    // Verdadeiro se a forma aceita `m` sem deixar de ser do mesmo tipo.
    virtual bool canTransform(const Mat4& m) const = 0;

    // Copia independente (usada para desfazer transformacoes).
    virtual std::unique_ptr<Shape> clone() const = 0;
};
