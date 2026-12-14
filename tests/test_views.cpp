// Testes das vistas prontas: zoom, pontos de fuga e projecoes paralelas.
#include <cmath>

#include "Check.h"
#include "scene/Views.h"

namespace {
double windowWidth(const Camera& camera) { return camera.xmax - camera.xmin; }

void everyDemoViewExists() {
    for (const char* name :
         {"final", "zoom_in", "zoom_out", "fuga1", "fuga2", "fuga3", "orto", "obliqua"}) {
        CHECK(findView(name).has_value());
    }
    CHECK(!findView("nao_existe").has_value());
}

// Zoom in tem janela menor que a final; zoom out, maior; mesmo olho.
void zoomViewsChangeOnlyTheWindow() {
    const Camera base = *findView("final");
    const Camera in = *findView("zoom_in");
    const Camera out = *findView("zoom_out");
    CHECK(windowWidth(in) < windowWidth(base));
    CHECK(windowWidth(out) > windowWidth(base));
    CHECK_NEAR(in.eye.x, base.eye.x);
    CHECK_NEAR(out.eye.z, base.eye.z);
}

// Pontos de fuga: 1 = olhar paralelo a z; 2 = olhar horizontal mas obliquo;
// 3 = olhar obliquo e inclinado (nenhuma componente nula).
void vanishingPointViewsHaveTheRightOrientation() {
    const Camera one = *findView("fuga1");
    const Vec3 d1 = one.at - one.eye;
    CHECK_NEAR(d1.x, 0.0);
    CHECK_NEAR(d1.y, 0.0);

    const Camera two = *findView("fuga2");
    const Vec3 d2 = two.at - two.eye;
    CHECK_NEAR(d2.y, 0.0);
    CHECK(std::abs(d2.x) > 0.1 && std::abs(d2.z) > 0.1);

    const Camera three = *findView("fuga3");
    const Vec3 d3 = three.at - three.eye;
    CHECK(std::abs(d3.x) > 0.1 && std::abs(d3.y) > 0.1 && std::abs(d3.z) > 0.1);
}

void parallelViewsUseTheirProjection() {
    CHECK(findView("orto")->projection == Projection::Orthographic);
    CHECK(findView("obliqua")->projection == Projection::Oblique);
    CHECK(findView("final")->projection == Projection::Perspective);
}
}  // namespace

int main() {
    everyDemoViewExists();
    zoomViewsChangeOnlyTheWindow();
    vanishingPointViewsHaveTheRightOrientation();
    parallelViewsUseTheirProjection();
    return 0;
}
