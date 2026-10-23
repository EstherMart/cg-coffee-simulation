#pragma once
#include "geometry/Ray.h"

// Camera em perspectiva definida por Eye/At/Up, distancia focal e janela.
struct Camera {
    Vec3 eye{0, 0, 0};
    Vec3 at{0, 0, -1};
    Vec3 up{0, 1, 0};
    double focalDistance = 1.0;  // distancia do olho ao plano da janela
    // Janela no plano da imagem, em coordenadas de camera.
    double xmin = -0.5, xmax = 0.5;
    double ymin = -0.5, ymax = 0.5;

    // Raio que passa pelo centro do pixel (column, row); row 0 e o topo da imagem.
    Ray rayThrough(int column, int row, int width, int height) const;
};
