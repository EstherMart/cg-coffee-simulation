#pragma once
#include "geometry/Shape.h"

// Esfera, cilindro ou cone deformado por uma matriz que eles nao aceitam sozinhos
// (cisalhamento ou escala nao uniforme). A forma original fica intacta: em vez de deformar
// a equacao, o raio e levado pela matriz inversa ate o espaco da forma, testado la, e o
// ponto e a normal voltam para o mundo.
class AffineShape : public Shape {
public:
    explicit AffineShape(std::unique_ptr<Shape> shape) : shape_(std::move(shape)) {}

    bool intersect(const Ray& ray, double tMin, double tMax, HitRecord& hit) const override;
    // Caixa dos 8 cantos transformados da caixa original: contem a forma, com alguma folga
    // quando ha cisalhamento ou rotacao.
    AABB bounds() const override;
    // Acumula `m` sobre as transformacoes anteriores.
    void transform(const Mat4& m) override;
    // Qualquer matriz afim inversivel.
    bool canTransform(const Mat4& m) const override;
    std::unique_ptr<Shape> clone() const override;

private:
    std::unique_ptr<Shape> shape_;
    Mat4 toWorld_ = Mat4::identity();
    Mat4 toLocal_ = Mat4::identity();  // inversa de toWorld_
};
