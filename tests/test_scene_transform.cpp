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

// Cisalhamento: malha aceita; esfera recusa sem lancar excecao e fica intacta.
void shearIsRefusedBySphereButAcceptedByMesh() {
    Scene scene = sceneWithBallAndBox();
    CHECK(scene.transformObject("ball", shearXY(0.5)) == TransformResult::NotSupported);
    CHECK_NEAR(scene.find("ball")->box.min.x, 0.5);
    CHECK(scene.transformObject("box", shearXY(0.5)) == TransformResult::Applied);
    CHECK_NEAR(scene.find("box")->box.max.x, 1.5);  // topo (y = 1) deslocado 0.5 em x
}
}  // namespace

int main() {
    translationMovesShapeAndBox();
    unknownObjectIsReported();
    shearIsRefusedBySphereButAcceptedByMesh();
    return 0;
}
