#include "camera/Camera.h"

#include <cmath>

namespace {
constexpr double kPi = 3.14159265358979323846;
}  // namespace

Ray Camera::rayThrough(int column, int row, int width, int height) const {
    // Base ortonormal da camera: a camera olha na direcao -w.
    const Vec3 w = normalize(eye - at);
    const Vec3 u = normalize(cross(up, w));
    const Vec3 v = cross(w, u);

    // Centro do pixel na janela, em coordenadas de camera.
    const double x = xmin + (column + 0.5) * (xmax - xmin) / width;
    const double y = ymax - (row + 0.5) * (ymax - ymin) / height;

    switch (projection) {
        case Projection::Orthographic:
            // Origem varre a janela; direcao fixa, perpendicular a ela.
            return {eye + u * x + v * y, -w};
        case Projection::Oblique: {
            // Origem varre a janela; direcao fixa, inclinada: a cada unidade de
            // profundidade o ponto aparece deslocado obliqueFactor na direcao do angulo.
            const double angle = obliqueAngleDegrees * kPi / 180.0;
            const Vec3 slant = (u * std::cos(angle) + v * std::sin(angle)) * obliqueFactor;
            return {eye + u * x + v * y, normalize(-w - slant)};
        }
        case Projection::Perspective:
        default:
            // Todos os raios saem do olho e passam pela janela a distancia d.
            return {eye, normalize(u * x + v * y - w * focalDistance)};
    }
}

void Camera::zoom(double factor) {
    const double cx = (xmin + xmax) / 2, cy = (ymin + ymax) / 2;
    const double hx = (xmax - xmin) / 2 * factor, hy = (ymax - ymin) / 2 * factor;
    xmin = cx - hx;
    xmax = cx + hx;
    ymin = cy - hy;
    ymax = cy + hy;
}
