#pragma once
#include "geometry/Ray.h"

// Tipo de projecao.
enum class Projection {
    Perspective,   // todos os raios saem do olho (Eye)
    Orthographic,  // raios paralelos, perpendiculares a janela
    Oblique,       // raios paralelos, inclinados em relacao a janela
};

// Camera definida por Eye/At/Up, distancia focal e janela.
struct Camera {
    Vec3 eye{0, 0, 0};
    Vec3 at{0, 0, -1};
    Vec3 up{0, 1, 0};
    double focalDistance = 1.0;  // distancia do olho ao plano da janela (so na perspectiva)
    // Janela no plano da imagem, em coordenadas de camera.
    double xmin = -0.5, xmax = 0.5;
    double ymin = -0.5, ymax = 0.5;

    Projection projection = Projection::Perspective;
    // Obliqua: a profundidade aparece deslocada na imagem por `obliqueFactor`
    // na direcao de `obliqueAngleDegrees` (1 = cavaleira, 0.5 = gabinete).
    double obliqueAngleDegrees = 45.0;
    double obliqueFactor = 0.5;

    // Raio que passa pelo centro do pixel (column, row); row 0 e o topo da imagem.
    Ray rayThrough(int column, int row, int width, int height) const;

    // Zoom pela janela: factor < 1 diminui o campo de visao (zoom in),
    // factor > 1 aumenta (zoom out). Mantem o centro da janela.
    void zoom(double factor);
};
