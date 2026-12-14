// Testes das projecoes (3.1, 3.2, 3.3) e do zoom (3.1.1).
#include <cmath>

#include "Check.h"
#include "camera/Camera.h"

namespace {
Camera frontCamera(Projection projection) {
    Camera camera;
    camera.eye = {0, 0, 5};
    camera.at = {0, 0, 0};
    camera.projection = projection;
    return camera;
}

// Perspectiva: raios saem todos do olho e divergem.
void perspectiveRaysStartAtTheEye() {
    const Camera camera = frontCamera(Projection::Perspective);
    const Ray corner = camera.rayThrough(0, 0, 3, 3);
    CHECK_NEAR(corner.origin.z, 5.0);
    CHECK(corner.direction.x < 0 && corner.direction.y > 0);
}

// Ortografica: mesma direcao (-w) para todo pixel; a origem e que varre a janela.
void orthographicRaysAreParallel() {
    const Camera camera = frontCamera(Projection::Orthographic);
    const Ray corner = camera.rayThrough(0, 0, 3, 3);
    const Ray center = camera.rayThrough(1, 1, 3, 3);
    CHECK_NEAR(corner.direction.z, -1.0);
    CHECK_NEAR(center.direction.z, -1.0);
    CHECK(corner.origin.x < center.origin.x && corner.origin.y > center.origin.y);
}

// Obliqua: raios paralelos entre si, mas nao perpendiculares a janela.
void obliqueRaysAreParallelAndSlanted() {
    Camera camera = frontCamera(Projection::Oblique);
    camera.obliqueAngleDegrees = 0;  // desloca a profundidade so em x
    camera.obliqueFactor = 1;        // cavaleira
    const Ray a = camera.rayThrough(0, 0, 3, 3);
    const Ray b = camera.rayThrough(2, 2, 3, 3);
    CHECK_NEAR(a.direction.x, b.direction.x);
    CHECK_NEAR(a.direction.z, b.direction.z);
    // Cavaleira a 0 graus: anda 1 em -x por unidade de profundidade (45 graus).
    CHECK_NEAR(a.direction.x / a.direction.z, 1.0);
}

// Zoom: fator < 1 encolhe a janela (zoom in), > 1 aumenta (zoom out), centro fixo.
void zoomScalesTheWindowAroundItsCenter() {
    Camera camera;
    camera.xmin = -1, camera.xmax = 3, camera.ymin = -2, camera.ymax = 2;
    camera.zoom(0.5);
    CHECK_NEAR(camera.xmin, 0.0);
    CHECK_NEAR(camera.xmax, 2.0);
    CHECK_NEAR(camera.ymin, -1.0);
    CHECK_NEAR(camera.ymax, 1.0);
    camera.zoom(2.0);
    CHECK_NEAR(camera.xmin, -1.0);
    CHECK_NEAR(camera.ymax, 2.0);
}
}  // namespace

int main() {
    perspectiveRaysStartAtTheEye();
    orthographicRaysAreParallel();
    obliqueRaysAreParallelAndSlanted();
    zoomScalesTheWindowAroundItsCenter();
    return 0;
}
