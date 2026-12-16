// Testes de Scene::transformObject: transformacoes aplicadas a objetos ja na cena.
#include <memory>

#include "Check.h"
#include "geometry/Sphere.h"
#include "geometry/TriangleMesh.h"
#include "scene/Scene.h"
#include "transform/Transform.h"

namespace {
const Material kMaterial{{0, 0, 0}, {1, 1, 1}, {0, 0, 0}, 1};

Scene sceneWithBallAndBox() {
    Scene scene;
    scene.add("ball", std::make_unique<Sphere>(Vec3(1, 1, 1), 0.5), kMaterial);
    scene.add("box", std::make_unique<TriangleMesh>(TriangleMesh::box({0, 0, 0}, {1, 1, 1})),
              kMaterial);
    return scene;
}

// Translacao move a forma e a caixa envolvente junto.
void translationMovesShapeAndBox() {
    Scene scene = sceneWithBallAndBox();
    CHECK(scene.transformObject("ball", translate(2, 0, 0)) == TransformResult::Applied);
    const AABB box = scene.find("ball")->box;
    CHECK_NEAR(box.min.x, 2.5);
    CHECK_NEAR(box.max.x, 3.5);
}

void unknownObjectIsReported() {
    Scene scene = sceneWithBallAndBox();
    CHECK(scene.transformObject("nao_existe", translate(1, 0, 0)) == TransformResult::NotFound);
}

// Esfera de raio 0.5 esticada 2x em y: vira um elipsoide, com ponto e normal no mundo.
void stretchedSphereIsHitAsAnEllipsoid() {
    Scene scene = sceneWithBallAndBox();
    const Vec3 center(1, 1, 1);
    CHECK(scene.transformObject("ball", translate(center) * scale(1, 2, 1) * translate(-center)) ==
          TransformResult::Applied);
    const Shape& shape = *scene.find("ball")->shape;
    HitRecord hit;
    CHECK(shape.intersect({{1, 5, 1}, {0, -1, 0}}, 0, 100, hit));
    CHECK_NEAR(hit.t, 3.0);  // topo em y = 2
    CHECK_NEAR(hit.point.y, 2.0);
    CHECK_NEAR(hit.normal.y, 1.0);
    // Fora do eixo: a normal e o gradiente de x^2 + (y/2)^2, nao o raio da esfera.
    CHECK(shape.intersect({{1.3, 5, 1}, {0, -1, 0}}, 0, 100, hit));
    const Vec3 expected = normalize(Vec3(0.3, (hit.point.y - 1) / 4, 0));
    CHECK_NEAR(dot(hit.normal, expected), 1.0);
    CHECK(!shape.intersect({{1.3, 5, 1}, {0, -1, 0}}, 0, 2.0, hit));  // tMax continua em metros
}

// Cisalhar e desfazer o cisalhamento devolve a mesma esfera.
void shearedSphereCanBeRestored() {
    Scene scene = sceneWithBallAndBox();
    CHECK(scene.transformObject("ball", shearXY(0.5)) == TransformResult::Applied);
    HitRecord hit;
    // O centro (1, 1, 1) foi para (1.5, 1, 1).
    CHECK(scene.find("ball")->shape->intersect({{1.5, 1, 5}, {0, 0, -1}}, 0, 100, hit));
    CHECK_NEAR(hit.point.z, 1.5);
    CHECK(scene.transformObject("ball", shearXY(-0.5)) == TransformResult::Applied);
    CHECK_NEAR(scene.find("ball")->box.min.x, 0.5);
}

void flatteningIsRefused() {
    Scene scene = sceneWithBallAndBox();
    CHECK(scene.transformObject("ball", scale(1, 0, 1)) == TransformResult::NotSupported);
    CHECK_NEAR(scene.find("ball")->box.max.y, 1.5);
}

void cloneIsIndependent() {
    Scene scene = sceneWithBallAndBox();
    scene.transformObject("ball", shearXY(0.5));
    const Scene copy = scene.clone();
    scene.transformObject("ball", translate(3, 0, 0));
    HitRecord hit;
    CHECK(copy.find("ball")->shape->intersect({{1.5, 1, 5}, {0, 0, -1}}, 0, 100, hit));
}

void meshIsSheared() {
    Scene scene = sceneWithBallAndBox();
    CHECK(scene.transformObject("box", shearXY(0.5)) == TransformResult::Applied);
    CHECK_NEAR(scene.find("box")->box.max.x, 1.5);  // topo (y = 1) deslocado 0.5 em x
}
}  // namespace

int main() {
    translationMovesShapeAndBox();
    unknownObjectIsReported();
    stretchedSphereIsHitAsAnEllipsoid();
    shearedSphereCanBeRestored();
    flatteningIsRefused();
    cloneIsIndependent();
    meshIsSheared();
    return 0;
}
