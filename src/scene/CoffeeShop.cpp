#include "scene/CoffeeShop.h"

#include "geometry/Cone.h"
#include "geometry/Cylinder.h"
#include "geometry/Sphere.h"
#include "geometry/TriangleMesh.h"

namespace {

// Materiais da cena: {ka, kd, ks, brilho}.
const Material kFloorWood{{0.20, 0.12, 0.06}, {0.55, 0.35, 0.18}, {0.10, 0.10, 0.10}, 10};
const Material kWall{{0.25, 0.22, 0.18}, {0.85, 0.78, 0.65}, {0.02, 0.02, 0.02}, 5};
const Material kDarkWood{{0.12, 0.07, 0.04}, {0.32, 0.19, 0.10}, {0.15, 0.15, 0.15}, 20};
const Material kMarble{{0.25, 0.25, 0.25}, {0.85, 0.85, 0.88}, {0.60, 0.60, 0.60}, 80};
const Material kCeramic{{0.25, 0.25, 0.25}, {0.95, 0.95, 0.95}, {0.70, 0.70, 0.70}, 60};
const Material kSteel{{0.15, 0.15, 0.17}, {0.40, 0.42, 0.46}, {0.90, 0.90, 0.90}, 120};
const Material kLampShade{{0.30, 0.10, 0.08}, {0.75, 0.25, 0.18}, {0.20, 0.20, 0.20}, 30};
const Material kBulb{{1.00, 0.95, 0.70}, {1.00, 0.95, 0.70}, {0.00, 0.00, 0.00}, 1};

// Sala de x, z em [0.1, 6.1] e altura de 0.1 a 3.1 (margem de 0.1 mantem tudo > 0).
constexpr double kRoomMin = 0.1;
constexpr double kRoomMax = 6.1;
constexpr double kFloorY = 0.1;
constexpr double kCeilingY = 3.1;

void addRoom(Scene& scene) {
    scene.add("floor",
              std::make_unique<TriangleMesh>(TriangleMesh::quad(
                  {kRoomMin, kFloorY, kRoomMin}, {kRoomMin, kFloorY, kRoomMax},
                  {kRoomMax, kFloorY, kRoomMax}, {kRoomMax, kFloorY, kRoomMin})),
              kFloorWood);
    scene.add("back_wall",
              std::make_unique<TriangleMesh>(TriangleMesh::quad(
                  {kRoomMin, kFloorY, kRoomMin}, {kRoomMax, kFloorY, kRoomMin},
                  {kRoomMax, kCeilingY, kRoomMin}, {kRoomMin, kCeilingY, kRoomMin})),
              kWall);
    scene.add("left_wall",
              std::make_unique<TriangleMesh>(TriangleMesh::quad(
                  {kRoomMin, kFloorY, kRoomMin}, {kRoomMin, kCeilingY, kRoomMin},
                  {kRoomMin, kCeilingY, kRoomMax}, {kRoomMin, kFloorY, kRoomMax})),
              kWall);
}

void addCounter(Scene& scene) {
    scene.add("counter_body",
              std::make_unique<TriangleMesh>(TriangleMesh::box({0.8, 0.1, 0.6}, {4.8, 1.1, 1.4})),
              kDarkWood);
    scene.add("counter_top",
              std::make_unique<TriangleMesh>(TriangleMesh::box({0.7, 1.1, 0.5}, {4.9, 1.15, 1.5})),
              kMarble);

    // Maquina de cafe: corpo metalico e boiler cilindrico.
    scene.add("coffee_machine",
              std::make_unique<TriangleMesh>(TriangleMesh::box({1.1, 1.15, 0.7}, {1.9, 1.65, 1.2})),
              kSteel);
    scene.add("machine_boiler",
              std::make_unique<Cylinder>(Vec3(1.5, 1.65, 0.95), 0.18, 0.2), kSteel);

    scene.add("counter_cup",
              std::make_unique<Cylinder>(Vec3(3.2, 1.15, 1.1), 0.09, 0.11), kCeramic);
    scene.add("sugar_bowl", std::make_unique<Sphere>(Vec3(4.1, 1.27, 1.0), 0.12), kCeramic);
}

void addStool(Scene& scene, const std::string& name, double x, double z) {
    scene.add(name + "_leg", std::make_unique<Cylinder>(Vec3(x, 0.1, z), 0.05, 0.6), kSteel);
    scene.add(name + "_seat", std::make_unique<Cylinder>(Vec3(x, 0.7, z), 0.22, 0.08), kLampShade);
}

void addTableWithLamp(Scene& scene, double x, double z) {
    scene.add("table_leg", std::make_unique<Cylinder>(Vec3(x, 0.1, z), 0.07, 0.7), kSteel);
    scene.add("table_top", std::make_unique<Cylinder>(Vec3(x, 0.8, z), 0.55, 0.05), kDarkWood);
    scene.add("table_cup", std::make_unique<Cylinder>(Vec3(x + 0.15, 0.85, z), 0.09, 0.11),
              kCeramic);

    // Luminaria pendente: cabo, cupula conica e lampada esferica sob ela.
    scene.add("lamp_cord", std::make_unique<Cylinder>(Vec3(x, 2.6, z), 0.015, kCeilingY - 2.6),
              kSteel);
    scene.add("lamp_shade", std::make_unique<Cone>(Vec3(x, 2.1, z), 0.35, 0.5), kLampShade);
    scene.add("lamp_bulb", std::make_unique<Sphere>(Vec3(x, 2.0, z), 0.08), kBulb);
}

}  // namespace

Scene buildCoffeeShop() {
    Scene scene;
    scene.ambientLight = {0.3, 0.3, 0.3};

    addRoom(scene);
    addCounter(scene);
    addStool(scene, "stool_1", 2.0, 2.0);
    addStool(scene, "stool_2", 3.2, 2.0);
    addTableWithLamp(scene, 4.2, 3.8);

    // Luz geral no teto e luz da luminaria sobre a mesa.
    scene.lights.push_back({{3.0, 2.9, 3.0}, {0.55, 0.55, 0.55}});
    scene.lights.push_back({{4.2, 1.95, 3.8}, {0.45, 0.40, 0.25}});
    return scene;
}
