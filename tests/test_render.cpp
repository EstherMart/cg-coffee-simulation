#include <memory>

#include "Check.h"
#include "camera/Camera.h"
#include "geometry/Sphere.h"
#include "scene/CoffeeShop.h"
#include "scene/Scene.h"

namespace {
void cameraCenterRayLooksAtTarget() {
    Camera camera;
    camera.eye = {0, 0, 5};
    camera.at = {0, 0, 0};
    // Pixel central de uma imagem 3x3 passa pelo centro da janela.
    const Ray ray = camera.rayThrough(1, 1, 3, 3);
    CHECK_NEAR(ray.direction.x, 0.0);
    CHECK_NEAR(ray.direction.y, 0.0);
    CHECK_NEAR(ray.direction.z, -1.0);
}

void cameraRowZeroIsTop() {
    Camera camera;
    camera.eye = {0, 0, 5};
    camera.at = {0, 0, 0};
    CHECK(camera.rayThrough(1, 0, 3, 3).direction.y > 0);
    CHECK(camera.rayThrough(0, 1, 3, 3).direction.x < 0);
}

void shadowRayIsBlockedByObject() {
    Scene scene;
    const Material material{{0, 0, 0}, {1, 1, 1}, {0, 0, 0}, 1};
    scene.add("blocker", std::make_unique<Sphere>(Vec3(0, 5, 0), 1), material);

    CHECK(scene.isOccluded({{0, 0, 0}, {0, 1, 0}}, 1e-4, 10.0));
    CHECK(!scene.isOccluded({{0, 0, 0}, {0, 1, 0}}, 1e-4, 3.0));  // luz antes do objeto
    CHECK(!scene.isOccluded({{0, 0, 0}, {1, 0, 0}}, 1e-4, 10.0));
}

// Requisito 1.2 (parcial): as luzes da cena ficam no primeiro octante.
// Os vertices dos objetos ainda nao sao expostos pela Scene para verificacao.
void coffeeShopLightsAreInFirstOctant() {
    const Scene scene = buildCoffeeShop();
    CHECK(!scene.lights.empty());
    for (const PointLight& light : scene.lights) {
        CHECK(light.position.x > 0 && light.position.y > 0 && light.position.z > 0);
    }
}
}  // namespace

int main() {
    cameraCenterRayLooksAtTarget();
    cameraRowZeroIsTop();
    shadowRayIsBlockedByObject();
    coffeeShopLightsAreInFirstOctant();
    return 0;
}
