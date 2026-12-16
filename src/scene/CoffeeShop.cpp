#include "scene/CoffeeShop.h"

#include <iostream>

#include "geometry/Cone.h"
#include "geometry/Cylinder.h"
#include "geometry/Sphere.h"
#include "geometry/TriangleMesh.h"
#include "io/ObjLoader.h"
#include "transform/Transform.h"

namespace {

// Materiais da cena: {ka, kd, ks, brilho}.
const Material kFloorWood{{0.20, 0.12, 0.06}, {0.55, 0.35, 0.18}, {0.10, 0.10, 0.10}, 10};
const Material kWall{{0.30, 0.28, 0.25}, {0.82, 0.78, 0.72}, {0.02, 0.02, 0.02}, 5};
const Material kCeiling{{1.00, 0.98, 0.95}, {0.80, 0.78, 0.75}, {0.00, 0.00, 0.00}, 1};
const Material kOak{{0.26, 0.18, 0.11}, {0.74, 0.54, 0.34}, {0.12, 0.12, 0.12}, 20};
const Material kChairWood{{0.30, 0.20, 0.11}, {0.70, 0.50, 0.30}, {0.10, 0.10, 0.10}, 15};
const Material kMarble{{0.30, 0.30, 0.30}, {0.90, 0.89, 0.87}, {0.50, 0.50, 0.50}, 80};
const Material kCeramic{{0.28, 0.28, 0.28}, {0.95, 0.95, 0.95}, {0.70, 0.70, 0.70}, 60};
const Material kKraft{{0.22, 0.15, 0.09}, {0.66, 0.47, 0.30}, {0.05, 0.05, 0.05}, 8};
const Material kSteel{{0.15, 0.15, 0.17}, {0.40, 0.42, 0.46}, {0.90, 0.90, 0.90}, 120};
const Material kMatteBlack{{0.03, 0.03, 0.03}, {0.08, 0.08, 0.09}, {0.40, 0.40, 0.40}, 60};
const Material kChalkboard{{0.04, 0.05, 0.05}, {0.10, 0.12, 0.12}, {0.05, 0.05, 0.05}, 5};
const Material kSmokedGlass{{0.08, 0.06, 0.05}, {0.25, 0.18, 0.12}, {0.90, 0.90, 0.90}, 150};
const Material kTerracotta{{0.25, 0.10, 0.06}, {0.72, 0.30, 0.18}, {0.20, 0.20, 0.20}, 30};
const Material kMokaRed{{0.25, 0.03, 0.03}, {0.75, 0.08, 0.08}, {0.80, 0.80, 0.80}, 90};
const Material kPastryPink{{0.30, 0.18, 0.22}, {0.95, 0.55, 0.68}, {0.30, 0.30, 0.30}, 40};
const Material kPastryRed{{0.28, 0.05, 0.05}, {0.85, 0.15, 0.15}, {0.40, 0.40, 0.40}, 50};
const Material kLampWhite{{0.70, 0.69, 0.66}, {0.92, 0.91, 0.88}, {0.30, 0.30, 0.30}, 40};
// "Emissivos": ka alto faz o objeto parecer aceso so com a luz ambiente.
const Material kBulb{{1.00, 0.95, 0.70}, {1.00, 0.95, 0.70}, {0.00, 0.00, 0.00}, 1};
const Material kSky{{2.20, 2.25, 2.30}, {0.00, 0.00, 0.00}, {0.00, 0.00, 0.00}, 1};

// Sala de x, z em [0.1, 6.1] e altura de 0.1 a 3.1 (margem de 0.1 mantem tudo > 0).
constexpr double kRoomMin = 0.1;
constexpr double kRoomMax = 6.1;
constexpr double kFloorY = 0.1;
constexpr double kCeilingY = 3.1;
constexpr double kCounterTopY = 1.15;

// Janela na parede esquerda (x = kRoomMin): vao em z e em y.
constexpr double kWindowZMin = 2.2, kWindowZMax = 4.2;
constexpr double kWindowYMin = 1.0, kWindowYMax = 2.6;

// Segunda mesa (a da esquerda, em primeiro plano).
constexpr double kSecondTableX = 2.0;
constexpr double kSecondTableZ = 3.3;

std::unique_ptr<TriangleMesh> boxMesh(const Vec3& min, const Vec3& max) {
    return std::make_unique<TriangleMesh>(TriangleMesh::box(min, max));
}

std::unique_ptr<TriangleMesh> quadMesh(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
    return std::make_unique<TriangleMesh>(TriangleMesh::quad(a, b, c, d));
}

// Piso de madeira: usa a textura se o arquivo existir (o programa roda da raiz do
// repositorio); senao cai no material liso, com um aviso.
Material floorMaterial() {
    // A imagem repete 3x3 vezes no piso de 6 x 6 m (cada copia cobre 2 m).
    const auto texture = Texture::load("assets/textures/piso_madeira.png", 3.0, 3.0);
    if (!texture) {
        std::cerr << "Aviso: assets/textures/piso_madeira.png nao encontrada; piso sem textura.\n";
        return kFloorWood;
    }
    Material material = kFloorWood;
    material.ka = {0.40, 0.40, 0.40};  // com textura: ambiente = 40% da cor da madeira
    material.texture = texture;
    return material;
}

// Parede esquerda (plano x = kRoomMin) montada em 4 retalhos ao redor do vao da janela.
void addLeftWallWithWindow(Scene& scene) {
    const double x = kRoomMin;
    auto patch = [&](const std::string& name, double z0, double z1, double y0, double y1) {
        scene.add(name, quadMesh({x, y0, z0}, {x, y1, z0}, {x, y1, z1}, {x, y0, z1}), kWall);
    };
    patch("left_wall", kRoomMin, kWindowZMin, kFloorY, kCeilingY);         // antes da janela
    patch("left_wall_front", kWindowZMax, kRoomMax, kFloorY, kCeilingY);   // depois da janela
    patch("left_wall_below", kWindowZMin, kWindowZMax, kFloorY, kWindowYMin);
    patch("left_wall_above", kWindowZMin, kWindowZMax, kWindowYMax, kCeilingY);

    // Moldura de madeira e travessa horizontal.
    constexpr double kFrame = 0.06, kDepth = 0.12;
    const double zMid = (kWindowZMin + kWindowZMax) / 2;
    scene.add("window_sill", boxMesh({x, kWindowYMin - kFrame, kWindowZMin - kFrame},
                                     {x + kDepth, kWindowYMin, kWindowZMax + kFrame}), kOak);
    scene.add("window_head", boxMesh({x, kWindowYMax, kWindowZMin - kFrame},
                                     {x + kDepth, kWindowYMax + kFrame, kWindowZMax + kFrame}), kOak);
    scene.add("window_jamb_back", boxMesh({x, kWindowYMin, kWindowZMin - kFrame},
                                          {x + kDepth, kWindowYMax, kWindowZMin}), kOak);
    scene.add("window_jamb_front", boxMesh({x, kWindowYMin, kWindowZMax},
                                           {x + kDepth, kWindowYMax, kWindowZMax + kFrame}), kOak);
    scene.add("window_mullion", boxMesh({x, kWindowYMin, zMid - kFrame / 2},
                                        {x + kDepth / 2, kWindowYMax, zMid + kFrame / 2}), kOak);
    scene.add("window_transom", boxMesh({x, 1.95, kWindowZMin}, {x + kDepth / 2, 1.99, kWindowZMax}),
              kOak);

    // Ceu claro do lado de fora: visivel pela janela, mas nao bloqueia o sol.
    const double sky = 0.05;
    scene.add("window_sky", quadMesh({sky, kWindowYMin - 0.3, kWindowZMin - 0.5},
                                     {sky, kWindowYMax + 0.3, kWindowZMin - 0.5},
                                     {sky, kWindowYMax + 0.3, kWindowZMax + 0.5},
                                     {sky, kWindowYMin - 0.3, kWindowZMax + 0.5}),
              kSky, /*castsShadow=*/false);
}

void addRoom(Scene& scene) {
    scene.add("floor",
              quadMesh({kRoomMin, kFloorY, kRoomMin}, {kRoomMin, kFloorY, kRoomMax},
                       {kRoomMax, kFloorY, kRoomMax}, {kRoomMax, kFloorY, kRoomMin}),
              floorMaterial());
    scene.add("back_wall",
              quadMesh({kRoomMin, kFloorY, kRoomMin}, {kRoomMax, kFloorY, kRoomMin},
                       {kRoomMax, kCeilingY, kRoomMin}, {kRoomMin, kCeilingY, kRoomMin}),
              kWall);
    scene.add("right_wall",
              quadMesh({kRoomMax, kFloorY, kRoomMin}, {kRoomMax, kFloorY, kRoomMax},
                       {kRoomMax, kCeilingY, kRoomMax}, {kRoomMax, kCeilingY, kRoomMin}),
              kWall);
    scene.add("ceiling",
              quadMesh({kRoomMin, kCeilingY, kRoomMin}, {kRoomMax, kCeilingY, kRoomMin},
                       {kRoomMax, kCeilingY, kRoomMax}, {kRoomMin, kCeilingY, kRoomMax}),
              kCeiling);
    addLeftWallWithWindow(scene);
}

// Moedor de cafe: corpo preto, gargalo e funil conico de vidro fumê
// com o apice para baixo. `transform` posiciona a copia (ex.: espelho).
void addGrinder(Scene& scene, const std::string& name, const Vec3& base, const Mat4& transform) {
    auto body = std::make_unique<Cylinder>(base, 0.09, 0.28);
    auto neck = std::make_unique<Cylinder>(base + Vec3(0, 0.28, 0), 0.045, 0.06);
    // Cone de cabeca para baixo: base no topo, eixo -y.
    auto hopper = std::make_unique<Cone>(base + Vec3(0, 0.47, 0), Vec3(0, -1, 0), 0.10, 0.13);
    body->transform(transform);
    neck->transform(transform);
    hopper->transform(transform);
    scene.add(name + "_body", std::move(body), kMatteBlack);
    scene.add(name + "_neck", std::move(neck), kMatteBlack);
    scene.add(name + "_hopper", std::move(hopper), kSmokedGlass);
}

// Quadro de menu apoiado no balcao: placa (lousa) sobre um fundo de madeira.
// `transform` e aplicado as duas malhas (cisalhamento, rotacao...).
void addMenuBoard(Scene& scene, const std::string& name, const Vec3& base, const Mat4& transform) {
    TriangleMesh frame = TriangleMesh::box(base + Vec3(-0.24, 0, -0.02), base + Vec3(0.24, 0.34, 0.0));
    TriangleMesh board = TriangleMesh::box(base + Vec3(-0.21, 0.03, 0.0), base + Vec3(0.21, 0.31, 0.005));
    frame.transform(transform);
    board.transform(transform);
    scene.add(name + "_frame", std::make_unique<TriangleMesh>(std::move(frame)), kOak);
    scene.add(name, std::make_unique<TriangleMesh>(std::move(board)), kChalkboard);
}

// Acucareiro: corpo esferico sobre um pe baixo, com tampa de aco (aba + cone) e puxador.
void addSugarBowl(Scene& scene, const Vec3& base) {
    scene.add("sugar_bowl_foot", std::make_unique<Cylinder>(base, 0.065, 0.02), kCeramic);
    scene.add("sugar_bowl", std::make_unique<Sphere>(base + Vec3(0, 0.115, 0), 0.10), kCeramic);
    scene.add("sugar_bowl_rim", std::make_unique<Cylinder>(base + Vec3(0, 0.172, 0), 0.090, 0.012), kSteel);
    scene.add("sugar_bowl_lid", std::make_unique<Cone>(base + Vec3(0, 0.184, 0), 0.084, 0.055), kSteel);
    scene.add("sugar_bowl_knob", std::make_unique<Sphere>(base + Vec3(0, 0.245, 0), 0.020), kSteel);
}

void addCounter(Scene& scene) {
    scene.add("counter_body", boxMesh({0.8, 0.1, 0.6}, {4.8, 1.1, 1.4}), kOak);
    scene.add("counter_top", boxMesh({0.7, 1.1, 0.5}, {4.9, kCounterTopY, 1.5}), kMarble);
    scene.add("counter_kick", boxMesh({0.85, 0.1, 1.40}, {4.75, 0.18, 1.42}), kMatteBlack);

    // Maquina de cafe: corpo metalico e boiler cilindrico.
    scene.add("coffee_machine", boxMesh({1.1, kCounterTopY, 0.7}, {1.9, 1.65, 1.2}), kSteel);
    scene.add("machine_boiler", std::make_unique<Cylinder>(Vec3(1.5, 1.65, 0.95), 0.18, 0.2),
              kSteel);

    scene.add("counter_cup", std::make_unique<Cylinder>(Vec3(3.2, kCounterTopY, 1.1), 0.09, 0.11),
              kCeramic);
    addSugarBowl(scene, {4.1, kCounterTopY, 1.0});

    // Dois moedores: o segundo e o espelho do primeiro no plano x = 4.1.
    const Vec3 grinderBase(3.75, kCounterTopY, 0.72);
    addGrinder(scene, "grinder_1", grinderBase, Mat4::identity());
    addGrinder(scene, "grinder_2", grinderBase, mirror(Vec3(4.1, 0, 0), Vec3(1, 0, 0)));

    // Quadro de menu: inclina para tras por cisalhamento em torno da base e depois
    // gira -20 graus em torno de um eixo inclinado (quaternio).
    const Vec3 board(2.2, kCounterTopY, 1.32);
    const Mat4 lean = translate(board) * shearZY(-0.18) * translate(-board);
    addMenuBoard(scene, "menu_board_1", board, rotateAround(Vec3(0, 1, 0.3), -20, board) * lean);

    // Prato com doces (esferas) ao lado do quadro.
    const Vec3 plate(2.98, kCounterTopY, 1.22);
    scene.add("pastry_plate", std::make_unique<Cylinder>(plate, 0.13, 0.015), kCeramic);
    const double top = kCounterTopY + 0.015 + 0.035;
    scene.add("macaron_1", std::make_unique<Sphere>(Vec3(2.93, top, 1.19), 0.035), kPastryPink);
    scene.add("macaron_2", std::make_unique<Sphere>(Vec3(3.02, top, 1.18), 0.035), kPastryRed);
    scene.add("macaron_3", std::make_unique<Sphere>(Vec3(2.98, top, 1.28), 0.035), kPastryPink);

    // Bandeja redonda encostada no fundo do balcao: disco girado em torno de x.
    auto tray = std::make_unique<Cylinder>(Vec3(2.45, 1.32, 0.62), 0.17, 0.015);
    const Vec3 trayCenter(2.45, 1.33, 0.62);
    tray->transform(translate(trayCenter) * rotateX(80) * translate(-trayCenter));
    scene.add("tray", std::move(tray), kOak);
}

// Pacote de cafe: cubo unitario escalado, girado e transladado,
// na ordem T * R * S. `lying` deita o pacote de lado com uma rotacao em z.
void addCoffeeBag(Scene& scene, const std::string& name, const Vec3& base, double yawDegrees,
                  bool lying) {
    TriangleMesh bag = TriangleMesh::box({-0.5, 0, -0.5}, {0.5, 1, 0.5});
    const Mat4 size = scale(0.12, 0.20, 0.08);
    const Mat4 pose = lying ? translate(0.10, 0.06, 0) * rotateZ(90) : Mat4::identity();
    bag.transform(translate(base) * rotateY(yawDegrees) * pose * size);
    scene.add(name, std::make_unique<TriangleMesh>(std::move(bag)), kKraft);
}

// Bule moka: base cilindrica vermelha e tampa conica.
void addMokaPot(Scene& scene, const std::string& name, const Vec3& base) {
    scene.add(name, std::make_unique<Cylinder>(base, 0.05, 0.12), kMokaRed);
    scene.add(name + "_lid", std::make_unique<Cone>(base + Vec3(0, 0.12, 0), 0.05, 0.05), kSteel);
}

// Prateleiras de madeira na parede do fundo, com copos, pacotes de cafe e mokas.
void addShelves(Scene& scene) {
    constexpr double kLowY = 2.00, kHighY = 2.45, kThick = 0.04;
    scene.add("shelf_low", boxMesh({0.9, kLowY, kRoomMin}, {4.7, kLowY + kThick, 0.42}), kOak);
    scene.add("shelf_high", boxMesh({0.9, kHighY, kRoomMin}, {4.7, kHighY + kThick, 0.42}), kOak);

    // Prateleira de baixo: copos brancos e pilhas de copos de papel kraft.
    const double low = kLowY + kThick;
    for (int i = 0; i < 4; ++i) {
        scene.add("shelf_cup_" + std::to_string(i + 1),
                  std::make_unique<Cylinder>(Vec3(2.2 + 0.22 * i, low, 0.27), 0.05, 0.11),
                  kCeramic);
    }
    scene.add("paper_cups_1", std::make_unique<Cylinder>(Vec3(3.3, low, 0.27), 0.045, 0.30), kKraft);
    scene.add("paper_cups_2", std::make_unique<Cylinder>(Vec3(3.45, low, 0.27), 0.045, 0.22), kCeramic);
    scene.add("paper_cups_3", std::make_unique<Cylinder>(Vec3(3.6, low, 0.27), 0.045, 0.26), kKraft);

    // Prateleira de cima: pacotes de cafe (um deitado) e tres mokas.
    const double high = kHighY + kThick;
    addCoffeeBag(scene, "coffee_bag_1", {1.10, high, 0.26}, 10, false);
    addCoffeeBag(scene, "coffee_bag_2", {1.32, high, 0.26}, -6, false);
    addCoffeeBag(scene, "coffee_bag_3", {1.55, high, 0.26}, 4, false);
    addCoffeeBag(scene, "coffee_bag_4", {1.85, high, 0.26}, 0, true);
    addMokaPot(scene, "moka_1", {3.9, high, 0.26});
    addMokaPot(scene, "moka_2", {4.1, high, 0.26});
    addMokaPot(scene, "moka_3", {4.3, high, 0.26});
}

// Luminaria pendente com luz spot apontada para baixo.
// A luz fica logo abaixo da lampada para o raio de sombra nao bater nela.
void addPendantLamp(Scene& scene, const std::string& name, double x, double z) {
    constexpr double kShadeY = 2.25;
    scene.add(name + "_cord", std::make_unique<Cylinder>(Vec3(x, kShadeY + 0.18, z), 0.008,
                                                         kCeilingY - kShadeY - 0.18),
              kMatteBlack);
    scene.add(name + "_shade", std::make_unique<Cone>(Vec3(x, kShadeY, z), 0.22, 0.18), kLampWhite);
    scene.add(name + "_bulb", std::make_unique<Sphere>(Vec3(x, kShadeY - 0.04, z), 0.05), kBulb);
    scene.spotLights.push_back(
        {{x, kShadeY - 0.11, z}, {0, -1, 0}, 40.0, 6.0, {0.40, 0.36, 0.28}});
}

// Xicara simples: pires (cilindro largo e baixo) e corpo
// (cilindro mais estreito) de pe sobre ele. `top` e a altura da superficie da mesa.
void addCupWithSaucer(Scene& scene, const std::string& name, double x, double top, double z) {
    constexpr double kSaucerHeight = 0.012;
    scene.add(name + "_saucer", std::make_unique<Cylinder>(Vec3(x, top, z), 0.15, kSaucerHeight),
              kCeramic);
    scene.add(name, std::make_unique<Cylinder>(Vec3(x, top + kSaucerHeight, z), 0.075, 0.10),
              kCeramic);
}

// Cadeira de malha (OBJ): fica de pe no piso em (x, z), girada `yawDegrees` em torno
// do eixo vertical (0 = frente para +z). Sem o arquivo, a cena segue sem a cadeira.
void addChair(Scene& scene, const std::string& name, const TriangleMesh& model, double x, double z,
              double yawDegrees) {
    const Vec3 base(x, kFloorY, z);
    TriangleMesh chair = model;
    placeMesh(chair, base, 0.92);
    chair.transform(rotateAround(Vec3(0, 1, 0), yawDegrees, base));
    scene.add(name, std::make_unique<TriangleMesh>(std::move(chair)), kChairWood);
}

// Mesa redonda de pedestal, com xicara e duas cadeiras frente a frente.
void addSecondTable(Scene& scene, double x, double z) {
    scene.add("table2_base", std::make_unique<Cylinder>(Vec3(x, kFloorY, z), 0.25, 0.03), kOak);
    scene.add("table2_leg", std::make_unique<Cylinder>(Vec3(x, kFloorY, z), 0.09, 0.70), kOak);
    scene.add("table2_top", std::make_unique<Cylinder>(Vec3(x, 0.80, z), 0.55, 0.05), kOak);
    addCupWithSaucer(scene, "table2_cup", x + 0.10, 0.85, z + 0.12);

    try {
        const TriangleMesh model = loadObj("assets/meshes/cadeira.obj");
        constexpr double kChairDistance = 0.72;  // do centro da mesa ao centro da cadeira
        addChair(scene, "chair_1", model, x + 0.10, z + kChairDistance, 180 + 10);  // de frente para a camera
        addChair(scene, "chair_2", model, x - 0.12, z - kChairDistance, -8);
    } catch (const std::exception& error) {
        std::cerr << "Aviso: cadeiras nao carregadas (" << error.what() << ").\n";
    }
}

void addStool(Scene& scene, const std::string& name, double x, double z) {
    scene.add(name + "_leg", std::make_unique<Cylinder>(Vec3(x, 0.1, z), 0.05, 0.6), kSteel);
    scene.add(name + "_seat", std::make_unique<Cylinder>(Vec3(x, 0.7, z), 0.22, 0.08), kTerracotta);
}

void addTableWithLamp(Scene& scene, double x, double z) {
    scene.add("table_leg", std::make_unique<Cylinder>(Vec3(x, 0.1, z), 0.07, 0.7), kOak);
    scene.add("table_top", std::make_unique<Cylinder>(Vec3(x, 0.8, z), 0.55, 0.05), kOak);
    addCupWithSaucer(scene, "table_cup", x + 0.15, 0.85, z);

    // Luminaria pendente: cabo, cupula conica e lampada esferica sob ela.
    scene.add("lamp_cord", std::make_unique<Cylinder>(Vec3(x, 2.55, z), 0.010, kCeilingY - 2.55),
              kMatteBlack);
    scene.add("lamp_shade", std::make_unique<Cone>(Vec3(x, 2.25, z), 0.28, 0.30), kLampWhite);
    scene.add("lamp_bulb", std::make_unique<Sphere>(Vec3(x, 2.19, z), 0.06), kBulb);
}

}  // namespace

Scene buildCoffeeShop() {
    Scene scene;
    scene.ambientLight = {0.36, 0.35, 0.34};

    addRoom(scene);
    addCounter(scene);
    addShelves(scene);
    addStool(scene, "stool_1", 2.0, 2.0);
    addStool(scene, "stool_2", 3.2, 2.0);
    addTableWithLamp(scene, 4.2, 3.8);
    addSecondTable(scene, kSecondTableX, kSecondTableZ);

    // Tres pendentes sobre o balcao, cada um com uma spot.
    addPendantLamp(scene, "pendant_1", 1.5, 1.0);
    addPendantLamp(scene, "pendant_2", 2.8, 1.0);
    addPendantLamp(scene, "pendant_3", 4.1, 1.0);

    // Pontuais: luz geral no teto e a da luminaria da mesa, logo abaixo da
    // lampada (dentro dela o raio de sombra bateria na propria esfera).
    scene.lights.push_back({{3.0, 2.9, 3.0}, {0.40, 0.40, 0.40}});
    scene.lights.push_back({{4.2, 2.08, 3.8}, {0.40, 0.36, 0.24}});

    // Direcional: sol entrando pela janela da esquerda.
    scene.directionalLights.push_back({{1.0, -0.55, -0.15}, {0.55, 0.50, 0.40}});
    return scene;
}
