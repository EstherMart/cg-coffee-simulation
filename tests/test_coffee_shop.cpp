#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>

#include "Check.h"
#include "scene/CoffeeShop.h"

namespace {
struct Named {
    AABB box;
    const SceneObject* object;
};

std::map<std::string, Named> index(const Scene& scene) {
    std::map<std::string, Named> objects;
    scene.forEachObject([&](const SceneObject& o) { objects[o.name] = {o.box, &o}; });
    return objects;
}

double centerX(const AABB& b) { return (b.min.x + b.max.x) / 2; }
double centerZ(const AABB& b) { return (b.min.z + b.max.z) / 2; }

// Xicara = pires + corpo (dois cilindros), de pe sobre a segunda mesa.
void cupSitsOnItsSaucerOnTheTable() {
    const Scene scene = buildCoffeeShop();  // mantem a cena viva: index() guarda ponteiros nela
    const auto objects = index(scene);
    for (const char* name : {"table2_top", "table2_leg", "table2_base", "table2_cup", "table2_cup_saucer"}) {
        CHECK(objects.count(name) == 1);
    }
    const AABB top = objects.at("table2_top").box;
    const AABB saucer = objects.at("table2_cup_saucer").box;
    const AABB cup = objects.at("table2_cup").box;

    CHECK_NEAR(saucer.min.y, top.max.y);  // pires apoiado no tampo
    CHECK_NEAR(cup.min.y, saucer.max.y);  // corpo apoiado no pires
    CHECK(cup.max.x - cup.min.x < saucer.max.x - saucer.min.x);  // corpo mais estreito
    CHECK(saucer.max.y - saucer.min.y < cup.max.y - cup.min.y);   // pires mais baixo
    CHECK_NEAR(centerX(cup), centerX(saucer));  // concentricos
    CHECK_NEAR(centerZ(cup), centerZ(saucer));

    // O pires inteiro cabe no tampo.
    CHECK(saucer.min.x > top.min.x && saucer.max.x < top.max.x);
    CHECK(saucer.min.z > top.min.z && saucer.max.z < top.max.z);

    // A xicara com alca (malha) nao esta mais no balcao.
    CHECK(objects.count("mesh_cup") == 0);
}

// As cadeiras vem de assets/meshes/cadeira.obj; so da para cobrar quando o programa
// roda da raiz do repositorio (onde esse caminho relativo existe).
void chairsStandOnTheFloorFacingTheTable() {
    if (!std::filesystem::exists("assets/meshes/cadeira.obj")) {
        std::fprintf(stderr, "  (cadeiras puladas: rode da raiz do repositorio)\n");
        return;
    }
    const Scene scene = buildCoffeeShop();  // mantem a cena viva: index() guarda ponteiros nela
    const auto objects = index(scene);
    CHECK(objects.count("chair_1") == 1 && objects.count("chair_2") == 1);
    const AABB top = objects.at("table2_top").box;
    const double tableX = centerX(top), tableZ = centerZ(top);

    for (const char* name : {"chair_1", "chair_2"}) {
        const AABB b = objects.at(name).box;
        CHECK_NEAR(b.min.y, 0.1);                 // pes no piso
        CHECK_NEAR(b.max.y - b.min.y, 0.92);      // altura da cadeira
        const double dist = std::hypot(centerX(b) - tableX, centerZ(b) - tableZ);
        CHECK(dist > 0.6 && dist < 0.9);          // ao lado da mesa, sem invadir o pedestal
        CHECK(objects.at(name).object->material.texture == nullptr);
    }
    // Uma de cada lado da mesa.
    CHECK(centerZ(objects.at("chair_1").box) > tableZ);
    CHECK(centerZ(objects.at("chair_2").box) < tableZ);
}

void floorUsesThePngTexture() {
    if (!std::filesystem::exists("assets/textures/piso_madeira.png")) return;
    const Scene scene = buildCoffeeShop();  // mantem a cena viva: index() guarda ponteiros nela
    const auto objects = index(scene);
    CHECK(objects.at("floor").object->material.texture != nullptr);
}
// Requisito 1.5: a cafeteria usa os quatro tipos de luz, todas no primeiro octante.
void coffeeShopUsesEveryLightType() {
    const Scene scene = buildCoffeeShop();
    CHECK(scene.ambientLight.x > 0);
    CHECK(!scene.lights.empty());
    CHECK(!scene.directionalLights.empty());
    CHECK(!scene.spotLights.empty());
    for (const SpotLight& spot : scene.spotLights) {
        CHECK(spot.position.x > 0 && spot.position.y > 0 && spot.position.z > 0);
    }
}
}  // namespace

int main() {
    cupSitsOnItsSaucerOnTheTable();
    chairsStandOnTheFloorFacingTheTable();
    floorUsesThePngTexture();
    coffeeShopUsesEveryLightType();
    return 0;
}
