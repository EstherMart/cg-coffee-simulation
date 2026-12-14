#include "scene/Views.h"

namespace {
// Camera em perspectiva com janela quadrada [-half, half].
Camera perspective(const Vec3& eye, const Vec3& at, double half, double focal = 1.0) {
    Camera camera;
    camera.eye = eye;
    camera.at = at;
    camera.up = {0, 1, 0};
    camera.focalDistance = focal;
    camera.xmin = -half, camera.xmax = half;
    camera.ymin = -half, camera.ymax = half;
    return camera;
}

// Camera de projecao paralela de frente para o fundo da sala; a janela e em metros.
Camera parallelFront(Projection projection) {
    Camera camera = perspective({2.8, 1.6, 6.0}, {2.8, 1.6, 0.1}, 2.0);
    camera.projection = projection;
    return camera;
}

std::vector<NamedView> buildViews() {
    const Camera finalView = perspective({4.0, 1.7, 5.95}, {2.4, 1.15, 1.0}, 0.72);

    Camera zoomIn = finalView;
    zoomIn.zoom(0.5);  // janela menor: campo de visao menor
    Camera zoomOut = finalView;
    zoomOut.zoom(1.5);  // janela maior: campo de visao maior

    Camera oblique = parallelFront(Projection::Oblique);
    oblique.obliqueAngleDegrees = 45;
    oblique.obliqueFactor = 0.5;  // gabinete

    return {
        {"final", "Vista principal da cafeteria (perspectiva)", finalView},
        {"zoom_in", "Vista final com a janela pela metade (zoom in)", zoomIn},
        {"zoom_out", "Vista final com a janela 1.5x maior (zoom out)", zoomOut},
        // 1 ponto de fuga: olhar perpendicular ao fundo; so as linhas em z convergem.
        {"fuga1", "Perspectiva com 1 ponto de fuga",
         perspective({3.1, 1.5, 5.9}, {3.1, 1.5, 0.1}, 0.75)},
        // 2 pontos de fuga: girada em y, olhar horizontal; x e z convergem, verticais paralelas.
        {"fuga2", "Perspectiva com 2 pontos de fuga",
         perspective({5.9, 1.5, 5.6}, {2.0, 1.5, 1.2}, 0.75)},
        // 3 pontos de fuga: girada em y e inclinada para baixo; x, y e z convergem.
        {"fuga3", "Perspectiva com 3 pontos de fuga",
         perspective({5.9, 3.0, 5.9}, {2.2, 0.4, 1.6}, 0.75)},
        {"orto", "Projecao ortografica frontal", parallelFront(Projection::Orthographic)},
        {"obliqua", "Projecao obliqua (gabinete, 45 graus)", oblique},
    };
}
}  // namespace

const std::vector<NamedView>& coffeeShopViews() {
    static const std::vector<NamedView> views = buildViews();
    return views;
}

std::optional<Camera> findView(const std::string& name) {
    for (const NamedView& view : coffeeShopViews()) {
        if (view.name == name) return view.camera;
    }
    return std::nullopt;
}
