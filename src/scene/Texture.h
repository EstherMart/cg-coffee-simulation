#pragma once
#include <memory>
#include <string>
#include <utility>

#include "io/Image.h"
#include "math/Vec3.h"

// Textura 2D amostrada por coordenadas UV (convencao do HitRecord: v = 0 embaixo,
// v = 1 em cima). UV fora de [0, 1] repete a imagem (wrap), e `repeatU`/`repeatV`
// dizem quantas copias cabem no intervalo [0, 1] (ladrilho, ex.: piso).
class Texture {
public:
    Texture(Image image, double repeatU = 1.0, double repeatV = 1.0, bool bilinear = true)
        : image_(std::move(image)), repeatU_(repeatU), repeatV_(repeatV), bilinear_(bilinear) {}

    // Le um PNG (ou PPM) do disco. Retorna nullptr se nao conseguir ler o arquivo.
    static std::shared_ptr<const Texture> load(const std::string& path, double repeatU = 1.0,
                                               double repeatV = 1.0, bool bilinear = true);

    // Cor da textura em (u, v). Com `bilinear` desligado, pega o pixel mais proximo.
    Color sample(double u, double v) const;

private:
    Image image_;
    double repeatU_;
    double repeatV_;
    bool bilinear_;
};
