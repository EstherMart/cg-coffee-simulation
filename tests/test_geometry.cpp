#include <memory>

#include "Check.h"
#include "geometry/Cone.h"
#include "geometry/Cylinder.h"
#include "geometry/Sphere.h"
#include "geometry/TriangleMesh.h"

namespace {
constexpr double kFar = 1e9;

bool cast(const Shape& shape, const Vec3& origin, const Vec3& direction, HitRecord& hit) {
    return shape.intersect({origin, normalize(direction)}, 1e-4, kFar, hit);
}

void sphereHitAndMiss() {
    const Sphere sphere({0, 0, 0}, 1);
    HitRecord hit;
    CHECK(cast(sphere, {0, 0, 5}, {0, 0, -1}, hit));
    CHECK_NEAR(hit.t, 4.0);
    CHECK_NEAR(hit.normal.z, 1.0);
    CHECK(!cast(sphere, {0, 2, 5}, {0, 0, -1}, hit));
}

void cylinderSideAndCap() {
    const Cylinder cylinder({0, 0, 0}, 1, 2);
    HitRecord hit;
    CHECK(cast(cylinder, {5, 1, 0}, {-1, 0, 0}, hit));
    CHECK_NEAR(hit.t, 4.0);
    CHECK_NEAR(hit.normal.x, 1.0);

    CHECK(cast(cylinder, {0, 5, 0}, {0, -1, 0}, hit));  // tampa superior
    CHECK_NEAR(hit.t, 3.0);
    CHECK_NEAR(hit.normal.y, 1.0);

    CHECK(!cast(cylinder, {5, 3, 0}, {-1, 0, 0}, hit));  // acima do topo
}

void coneSideAndBase() {
    const Cone cone({0, 0, 0}, 1, 2);  // apice em (0, 2, 0)
    HitRecord hit;
    CHECK(cast(cone, {5, 0.5, 0}, {-1, 0, 0}, hit));  // raio em y = 0.5 vale 0.75
    CHECK_NEAR(hit.point.x, 0.75);

    CHECK(cast(cone, {0, -5, 0}, {0, 1, 0}, hit));  // base
    CHECK_NEAR(hit.t, 5.0);
    CHECK_NEAR(hit.normal.y, -1.0);

    CHECK(!cast(cone, {5, 2.5, 0}, {-1, 0, 0}, hit));  // acima do apice
}

void boxFaces() {
    const TriangleMesh box = TriangleMesh::box({0, 0, 0}, {1, 1, 1});
    HitRecord hit;
    CHECK(cast(box, {0.5, 0.5, 5}, {0, 0, -1}, hit));
    CHECK_NEAR(hit.t, 4.0);
    CHECK_NEAR(std::abs(hit.normal.z), 1.0);
    CHECK(!cast(box, {2, 0.5, 5}, {0, 0, -1}, hit));
}

void closestHitKeepsNearest() {
    const TriangleMesh box = TriangleMesh::box({0, 0, 0}, {1, 1, 1});
    HitRecord hit;
    // Com tMax abaixo da primeira face, nada deve ser aceito.
    CHECK(!box.intersect({{0.5, 0.5, 5}, {0, 0, -1}}, 1e-4, 3.0, hit));
}

void hitRecordUvStartsAtZero() {
    const HitRecord hit;
    CHECK_NEAR(hit.u, 0.0);
    CHECK_NEAR(hit.v, 0.0);
}

void acceptResetsUv() {
    const Ray ray{{0, 0, 0}, {0, 0, 1}};
    HitRecord hit;
    // Simula uma forma anterior que deixou UV preenchido.
    hit.u = 0.4;
    hit.v = 0.7;
    CHECK(hit.accept(ray, 2.0, {0, 0, -1}, 1e-4, kFar));
    CHECK_NEAR(hit.u, 0.0);
    CHECK_NEAR(hit.v, 0.0);

    // Ponto rejeitado nao mexe no registro.
    hit.u = 0.4;
    CHECK(!hit.accept(ray, 5.0, {0, 0, -1}, 1e-4, 3.0));
    CHECK_NEAR(hit.u, 0.4);
}

void checkBox(const AABB& box, const Vec3& min, const Vec3& max) {
    CHECK_NEAR(box.min.x, min.x);
    CHECK_NEAR(box.min.y, min.y);
    CHECK_NEAR(box.min.z, min.z);
    CHECK_NEAR(box.max.x, max.x);
    CHECK_NEAR(box.max.y, max.y);
    CHECK_NEAR(box.max.z, max.z);
}

void sphereBoundsIsCenterPlusMinusRadius() {
    checkBox(Sphere({1, 2, 3}, 0.5).bounds(), {0.5, 1.5, 2.5}, {1.5, 2.5, 3.5});
}

void cylinderBoundsCoversBaseTopAndRadius() {
    checkBox(Cylinder({1, 2, 3}, 0.5, 4).bounds(), {0.5, 2, 2.5}, {1.5, 6, 3.5});
}

void coneBoundsCoversBaseApexAndRadius() {
    checkBox(Cone({1, 2, 3}, 0.5, 4).bounds(), {0.5, 2, 2.5}, {1.5, 6, 3.5});
}

void meshBoundsIsMinMaxOfVertices() {
    // Vertices fora de ordem: a caixa nao pode depender do primeiro vertice.
    const TriangleMesh mesh({{2, -1, 5}, {-3, 4, 0}, {1, 1, 7}}, {{0, 1, 2}});
    checkBox(mesh.bounds(), {-3, -1, 0}, {2, 4, 7});
    checkBox(TriangleMesh::box({0.1, 0.2, 0.3}, {1, 2, 3}).bounds(), {0.1, 0.2, 0.3}, {1, 2, 3});
}
}  // namespace

int main() {
    sphereHitAndMiss();
    cylinderSideAndCap();
    coneSideAndBase();
    boxFaces();
    closestHitKeepsNearest();
    hitRecordUvStartsAtZero();
    acceptResetsUv();
    sphereBoundsIsCenterPlusMinusRadius();
    cylinderBoundsCoversBaseTopAndRadius();
    coneBoundsCoversBaseApexAndRadius();
    meshBoundsIsMinMaxOfVertices();
    return 0;
}
