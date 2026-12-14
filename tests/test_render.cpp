#include <memory>

#include "Check.h"
#include "camera/Camera.h"
#include "geometry/Sphere.h"
#include "render/Shading.h"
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

// Cena de teste das luzes: esfera unitaria na origem vista de +z; o ponto
// atingido e (0, 0, 1), normal (0, 0, 1). Ambiente 1 e ka 0.1, entao a cor
// minima (so ambiente) e 0.1; kd 1 e ks 0, entao cada luz soma so a difusa.
const Material kLightTestMaterial{{0.1, 0.1, 0.1}, {1, 1, 1}, {0, 0, 0}, 1};

Scene lightTestScene() {
    Scene scene;
    scene.ambientLight = {1, 1, 1};
    scene.add("sphere", std::make_unique<Sphere>(Vec3(0, 0, 0), 1), kLightTestMaterial);
    return scene;
}

// Cor (canal vermelho) do ponto da frente da esfera.
double frontColor(const Scene& scene) {
    const Ray ray{{0, 0, 5}, {0, 0, -1}};
    HitRecord hit;
    const SceneObject* object = scene.closestHit(ray, 1e-4, 1e9, hit);
    CHECK(object != nullptr);
    return shade(scene, ray, hit, object->material).x;
}

// 1.5.2: dentro do cone, (cos theta)^exponent; fora do cone, so ambiente.
void spotLightIlluminatesOnlyInsideItsCone() {
    Scene scene = lightTestScene();
    scene.spotLights.push_back({{0, 0, 5}, {0, 0, -1}, 30, 2, {1, 1, 1}});
    CHECK_NEAR(frontColor(scene), 1.1);  // no eixo: theta = 0, fator 1

    const double tilt = 20 * 3.14159265358979323846 / 180;  // eixo 20 graus fora do ponto
    scene.spotLights[0].direction = {std::sin(tilt), 0, -std::cos(tilt)};
    CHECK_NEAR(frontColor(scene), 0.1 + std::pow(std::cos(tilt), 2));

    scene.spotLights[0].direction = {1, 0, 0};  // 90 graus > 30: fora do cone
    CHECK_NEAR(frontColor(scene), 0.1);
}

// 1.5.3: so a direcao importa; ilumina o lado virado para a luz.
void directionalLightDependsOnlyOnDirection() {
    Scene scene = lightTestScene();
    scene.directionalLights.push_back({{0, 0, -1}, {1, 1, 1}});  // viaja para -z
    CHECK_NEAR(frontColor(scene), 1.1);

    scene.directionalLights[0].direction = {0, 0, 1};  // vem de tras da esfera
    CHECK_NEAR(frontColor(scene), 0.1);
}

// A luz direcional esta no infinito: um objeto bem longe no caminho ainda faz sombra.
void directionalLightCastsShadowFromFarAway() {
    Scene scene = lightTestScene();
    scene.directionalLights.push_back({{0, 0, -1}, {1, 1, 1}});
    scene.add("far_blocker", std::make_unique<Sphere>(Vec3(0, 0, 50), 1), kLightTestMaterial);
    CHECK_NEAR(frontColor(scene), 0.1);
}

// Requisito 1.2: as luzes da cena ficam no primeiro octante.
void coffeeShopLightsAreInFirstOctant() {
    const Scene scene = buildCoffeeShop();
    CHECK(!scene.lights.empty());
    for (const PointLight& light : scene.lights) {
        CHECK(light.position.x > 0 && light.position.y > 0 && light.position.z > 0);
    }
}

// Requisito 1.2: a caixa de cada objeto (logo, todos os seus vertices) fica no
// primeiro octante. Lista todos os objetos fora antes de falhar.
void coffeeShopObjectsAreInFirstOctant() {
    const Scene scene = buildCoffeeShop();
    int objects = 0;
    int outside = 0;
    scene.forEachObject([&](const SceneObject& object) {
        ++objects;
        const AABB box = object.shape->bounds();
        if (box.min.x > 0 && box.min.y > 0 && box.min.z > 0) return;
        ++outside;
        std::fprintf(stderr, "fora do primeiro octante: \"%s\" (min = %g, %g, %g)\n",
                     object.name.c_str(), box.min.x, box.min.y, box.min.z);
    });
    CHECK(objects > 0);
    CHECK(outside == 0);
}
}  // namespace

int main() {
    cameraCenterRayLooksAtTarget();
    cameraRowZeroIsTop();
    shadowRayIsBlockedByObject();
    spotLightIlluminatesOnlyInsideItsCone();
    directionalLightDependsOnlyOnDirection();
    directionalLightCastsShadowFromFarAway();
    coffeeShopLightsAreInFirstOctant();
    coffeeShopObjectsAreInFirstOctant();
    return 0;
}
