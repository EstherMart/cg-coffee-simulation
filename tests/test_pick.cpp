// Testes do pick.
#include <memory>

#include "Check.h"
#include "geometry/Sphere.h"
#include "ui/Pick.h"

namespace {
const Material kMaterial{{0, 0, 0}, {1, 1, 1}, {0, 0, 0}, 1};

Camera frontCamera() {
    Camera camera;
    camera.eye = {0, 0, 5};
    camera.at = {0, 0, 0};
    return camera;
}

// Pixel central ve a esfera mais proxima; o canto ve o fundo.
void pickReturnsTheClosestObjectUnderThePixel() {
    Scene scene;
    scene.add("near", std::make_unique<Sphere>(Vec3(0, 0, 1), 0.5), kMaterial);
    scene.add("far", std::make_unique<Sphere>(Vec3(0, 0, -2), 1.0), kMaterial);

    const auto center = pick(scene, frontCamera(), 50, 50, 101, 101);
    CHECK(center.has_value());
    CHECK(center->name == "near");
    CHECK_NEAR(center->point.z, 1.5);
    CHECK_NEAR(center->distance, 3.5);

    CHECK(!pick(scene, frontCamera(), 0, 0, 101, 101).has_value());
}

void pixelOutsideTheImageIsEmpty() {
    Scene scene;
    scene.add("ball", std::make_unique<Sphere>(Vec3(0, 0, 0), 1), kMaterial);
    CHECK(!pick(scene, frontCamera(), -1, 5, 10, 10).has_value());
    CHECK(!pick(scene, frontCamera(), 5, 10, 10, 10).has_value());
}
}  // namespace

int main() {
    pickReturnsTheClosestObjectUnderThePixel();
    pixelOutsideTheImageIsEmpty();
    return 0;
}
