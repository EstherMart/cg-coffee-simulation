#include <memory>

#include "Check.h"
#include "geometry/AABB.h"
#include "geometry/Sphere.h"
#include "geometry/TriangleMesh.h"
#include "scene/Scene.h"

namespace {
const AABB kBox{{0, 0, 0}, {1, 1, 1}};

void rayThroughBoxHits() {
    CHECK(kBox.intersects({{0.5, 0.5, 5}, {0, 0, -1}}, 0, 1e9));
    CHECK(kBox.intersects({{-2, -2, -2}, normalize(Vec3(1, 1, 1))}, 0, 1e9));  // pela diagonal
}

void rayMissingBoxIsRejected() {
    CHECK(!kBox.intersects({{3, 0.5, 5}, {0, 0, -1}}, 0, 1e9));       // passa ao lado
    CHECK(!kBox.intersects({{0.5, 0.5, 5}, {0, 0, 1}}, 0, 1e9));      // caixa fica atras
}

void tRangeIsRespected() {
    const Ray ray{{0.5, 0.5, 5}, {0, 0, -1}};  // entra em t = 4, sai em t = 5
    CHECK(!kBox.intersects(ray, 0, 3.9));      // objeto alem de tMax
    CHECK(!kBox.intersects(ray, 5.1, 9));      // objeto antes de tMin
    CHECK(kBox.intersects(ray, 0, 4.5));
}

void parallelRayInsideAndOutsideSlab() {
    CHECK(kBox.intersects({{-1, 0.5, 0.5}, {1, 0, 0}}, 0, 1e9));   // paralelo a y e z, dentro
    CHECK(!kBox.intersects({{-1, 1.5, 0.5}, {1, 0, 0}}, 0, 1e9));  // paralelo, fora em y
}

// Piso e paredes sao quadrilateros planos: a caixa tem espessura zero.
void flatBoxIsStillHit() {
    const TriangleMesh floor =
        TriangleMesh::quad({0, 0, 0}, {0, 0, 4}, {4, 0, 4}, {4, 0, 0});
    const AABB flat = floor.bounds();
    CHECK(flat.min.y == flat.max.y);
    CHECK(flat.intersects({{1, 3, 1}, {0, -1, 0}}, 1e-4, 1e9));
    CHECK(flat.intersects({{1, 3, 1}, normalize(Vec3(0.3, -1, 0.2))}, 1e-4, 1e9));
}

void sceneResultsMatchWithBoxCulling() {
    Scene scene;
    const Material material{{0, 0, 0}, {1, 1, 1}, {0, 0, 0}, 1};
    scene.add("near", std::make_unique<Sphere>(Vec3(0, 0, 0), 1), material);
    scene.add("far", std::make_unique<Sphere>(Vec3(0, 0, -5), 1), material);
    scene.add("aside", std::make_unique<Sphere>(Vec3(10, 0, 0), 1), material);

    HitRecord hit;
    const SceneObject* object = scene.closestHit({{0, 0, 5}, {0, 0, -1}}, 1e-4, 1e9, hit);
    CHECK(object != nullptr && object->name == "near");
    CHECK_NEAR(hit.t, 4.0);

    object = scene.closestHit({{10, 0, 5}, {0, 0, -1}}, 1e-4, 1e9, hit);
    CHECK(object != nullptr && object->name == "aside");
    CHECK(scene.closestHit({{0, 5, 5}, {0, 0, -1}}, 1e-4, 1e9, hit) == nullptr);

    // Sombra: so o que esta entre a origem e a luz bloqueia.
    CHECK(scene.isOccluded({{0, 0, 5}, {0, 0, -1}}, 1e-4, 10.0));
    CHECK(!scene.isOccluded({{0, 0, 5}, {0, 0, -1}}, 1e-4, 3.0));
    CHECK(!scene.isOccluded({{0, 5, 5}, {0, 0, -1}}, 1e-4, 100.0));
}

void sceneObjectKeepsItsBox() {
    Scene scene;
    const Material material{{0, 0, 0}, {1, 1, 1}, {0, 0, 0}, 1};
    const SceneObject* object = scene.add("ball", std::make_unique<Sphere>(Vec3(2, 3, 4), 1), material);
    CHECK_NEAR(object->box.min.x, 1);
    CHECK_NEAR(object->box.max.z, 5);
}
// Objeto com castsShadow = false aparece para o raio primario, mas nao faz sombra.
void objectThatCastsNoShadowDoesNotOcclude() {
    Scene scene;
    const Material material{{0, 0, 0}, {1, 1, 1}, {0, 0, 0}, 1};
    scene.add("sky", std::make_unique<Sphere>(Vec3(0, 5, 0), 1), material, /*castsShadow=*/false);
    const Ray up{{0, 0, 0}, {0, 1, 0}};
    CHECK(!scene.isOccluded(up, 1e-4, 10.0));
    HitRecord hit;
    CHECK(scene.closestHit(up, 1e-4, 10.0, hit) != nullptr);
}
}  // namespace

int main() {
    rayThroughBoxHits();
    rayMissingBoxIsRejected();
    tRangeIsRespected();
    parallelRayInsideAndOutsideSlab();
    flatBoxIsStillHit();
    sceneResultsMatchWithBoxCulling();
    sceneObjectKeepsItsBox();
    objectThatCastsNoShadowDoesNotOcclude();
    return 0;
}
