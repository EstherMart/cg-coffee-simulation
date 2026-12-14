#pragma once
#include <memory>

#include "math/Vec3.h"
#include "scene/Texture.h"

// Coeficientes do modelo de Phong.
struct Material {
    Color ka;          // ambiente
    Color kd;          // difusa
    Color ks;          // especular
    double shininess;  // brilho especular

    // Textura opcional (nullptr = sem textura). Com textura, a cor da textura no
    // ponto atingido substitui `kd`, e `ka` passa a ser multiplicado por ela
    // (ex.: ka = {0.4, 0.4, 0.4} deixa o ambiente 40% da cor da textura).
    std::shared_ptr<const Texture> texture = nullptr;
};
