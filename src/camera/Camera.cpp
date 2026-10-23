#include "camera/Camera.h"

Ray Camera::rayThrough(int column, int row, int width, int height) const {
    // Base ortonormal da camera: a camera olha na direcao -w.
    const Vec3 w = normalize(eye - at);
    const Vec3 u = normalize(cross(up, w));
    const Vec3 v = cross(w, u);

    const double x = xmin + (column + 0.5) * (xmax - xmin) / width;
    const double y = ymax - (row + 0.5) * (ymax - ymin) / height;

    return {eye, normalize(u * x + v * y - w * focalDistance)};
}
