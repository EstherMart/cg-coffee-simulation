// Testes dos comandos do terminal interativo (sem renderizar).
#include <memory>
#include <string>

#include "Check.h"
#include "geometry/Sphere.h"
#include "geometry/TriangleMesh.h"
#include "ui/Console.h"

namespace {
const Material kMaterial{{0, 0, 0}, {1, 1, 1}, {0, 0, 0}, 1};

Session smallSession() {
    Session session;
    session.scene.add("ball", std::make_unique<Sphere>(Vec3(2, 2, 2), 0.5), kMaterial);
    session.scene.add("box", std::make_unique<TriangleMesh>(TriangleMesh::box({1, 1, 1}, {2, 2, 2})),
                      kMaterial);
    session.camera.eye = {2, 2, 10};
    session.camera.at = {2, 2, 0};
    session.width = session.height = 11;
    return session;
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

void translateMovesTheObjectAndAsksForRender() {
    Session session = smallSession();
    const CommandResult result = execute(session, "translate ball 1 0 0");
    CHECK(result.rerender);
    CHECK_NEAR(session.scene.find("ball")->box.min.x, 2.5);
}

// Rotacao em torno do proprio centro: a caixa do cubo nao sai do lugar com 90 graus.
void rotateUsesTheObjectCenterAsPivot() {
    Session session = smallSession();
    CHECK(execute(session, "rotate box y 90").rerender);
    CHECK_NEAR(session.scene.find("box")->box.min.x, 1.0);
    CHECK(execute(session, "rotate box axis 1 1 0 45").rerender);
}

// Porta girando pela dobradica: com pivo no canto (1, 1, 1), o cubo [1,2]^3 girado 90 graus
// em y (+z vai para +x, +x vai para -z) ocupa x em [1, 2] e z em [0, 1].
void rotateAcceptsAChosenPivot() {
    Session session = smallSession();
    CHECK(execute(session, "rotate box y 90 pivot 1 1 1").rerender);
    CHECK_NEAR(session.scene.find("box")->box.min.x, 1.0);
    CHECK_NEAR(session.scene.find("box")->box.min.z, 0.0);
    CHECK_NEAR(session.scene.find("box")->box.max.z, 1.0);

    Session byAxis = smallSession();
    CHECK(execute(byAxis, "rotate box axis 0 1 0 90 pivot 1 1 1").rerender);
    CHECK_NEAR(byAxis.scene.find("box")->box.min.z, 0.0);
}

void scaleAndShearAcceptAChosenPivot() {
    Session session = smallSession();
    CHECK(execute(session, "scale box 2 pivot 1 1 1").rerender);
    CHECK_NEAR(session.scene.find("box")->box.min.x, 1.0);
    CHECK_NEAR(session.scene.find("box")->box.max.x, 3.0);

    Session sheared = smallSession();
    CHECK(execute(sheared, "shear box xy 1 pivot 1 2 1").rerender);  // topo parado, base desliza
    CHECK_NEAR(sheared.scene.find("box")->box.min.x, 0.0);
    CHECK_NEAR(sheared.scene.find("box")->box.max.x, 2.0);
}

void pivotPickUsesTheLastPickedPoint() {
    Session session = smallSession();
    CHECK(contains(execute(session, "rotate box y 90 pivot pick").message, "faca um pick"));
    execute(session, "pick 5 5");  // frente da bola: (2, 2, 2.5)
    CHECK(session.lastPick.has_value());
    CHECK_NEAR(session.lastPick->z, 2.5);
    CHECK(contains(execute(session, "rotate box y 90 pivot pick").message, "pivo (2.000, 2.000, 2.500)"));
    CHECK(contains(execute(session, "rotate box y 90 pivot 1 2").message, "uso do pivo"));
    CHECK(contains(execute(session, "rotate box y 90 pivot").message, "uso do pivo"));
}

void moveToPutsTheBaseCenterOnThePoint() {
    Session session = smallSession();
    CHECK(execute(session, "moveto box 4 5").rerender);  // x z: altura mantida
    CHECK_NEAR(session.scene.find("box")->box.min.x, 3.5);
    CHECK_NEAR(session.scene.find("box")->box.min.y, 1.0);
    CHECK_NEAR(session.scene.find("box")->box.min.z, 4.5);
    CHECK(execute(session, "moveto box 4 0.1 5").rerender);
    CHECK_NEAR(session.scene.find("box")->box.min.y, 0.1);
    CHECK(contains(execute(session, "moveto box 4").message, "uso:"));
    CHECK(contains(execute(session, "moveto box 4 a 5").message, "uso:"));
}

void colorChangesTheMaterialAndKeepsTheAmbientRatio() {
    Session session = smallSession();
    session.scene.setMaterial("ball", {{0.2, 0.2, 0.2}, {0.4, 0.4, 0.4}, {1, 1, 1}, 9});
    CHECK(execute(session, "color ball 0 0 1").rerender);
    const Material& material = session.scene.find("ball")->material;
    CHECK_NEAR(material.kd.x, 0.0);
    CHECK_NEAR(material.kd.z, 1.0);
    CHECK_NEAR(material.ka.z, 0.5);
    CHECK_NEAR(material.ks.x, 1.0);
    CHECK(!execute(session, "color ball 0 0 255").rerender);
    CHECK(!execute(session, "color ghost 0 0 1").rerender);
}

void lightCommandsChangeAndSwitchLights() {
    Session session = smallSession();
    session.scene.lights.push_back({{1, 5, 1}, {0.5, 0.5, 0.5}});
    session.scene.directionalLights.push_back({{0, -1, 0}, {0.3, 0.3, 0.3}});
    session.scene.spotLights.push_back({{2, 5, 2}, {0, -1, 0}, 40, 6, {0.4, 0.4, 0.4}});
    CHECK(contains(execute(session, "light").message, "4 luzes"));

    CHECK(execute(session, "light spot_1 pos 1 2 3").rerender);
    CHECK_NEAR(session.scene.spotLights[0].position.z, 3.0);
    CHECK(execute(session, "light spot_1 cutoff 15").rerender);
    CHECK_NEAR(session.scene.spotLights[0].cutoffDegrees, 15.0);
    CHECK(execute(session, "light spot_1 exp 1").rerender);
    CHECK_NEAR(session.scene.spotLights[0].exponent, 1.0);
    CHECK(execute(session, "light dir_1 dir 1 -1 0").rerender);
    CHECK_NEAR(session.scene.directionalLights[0].direction.x, 1.0);

    // Campos que o tipo de luz nao tem, e valores invalidos, sao explicados.
    CHECK(contains(execute(session, "light dir_1 pos 1 1 1").message, "nao tem posicao"));
    CHECK(contains(execute(session, "light point_1 dir 1 1 1").message, "nao tem direcao"));
    CHECK(contains(execute(session, "light point_1 cutoff 10").message, "nao tem cone"));
    CHECK(!execute(session, "light spot_1 cutoff 120").rerender);
    CHECK(contains(execute(session, "light spot_9 off").message, "nao existe"));

    // Apagar duas vezes nao perde a intensidade original.
    CHECK(execute(session, "light point_1 off").rerender);
    execute(session, "light all off");
    CHECK_NEAR(session.scene.lights[0].intensity.x, 0.0);
    CHECK_NEAR(session.scene.ambientLight.x, 0.0);
    execute(session, "light all on");
    CHECK_NEAR(session.scene.lights[0].intensity.x, 0.5);
    CHECK_NEAR(session.scene.ambientLight.x, 0.2);
}

// Esticar so em y com a base fixa: o objeto cresce para cima e nao atravessa o chao.
void sphereAcceptsShearAndNonUniformScale() {
    Session session = smallSession();
    CHECK(execute(session, "scale ball 1 2 1").rerender);
    CHECK_NEAR(session.scene.find("ball")->box.min.y, 1.5);
    CHECK_NEAR(session.scene.find("ball")->box.max.y, 3.5);
    CHECK(execute(session, "shear ball xy 0.5").rerender);
    CHECK(!execute(session, "scale ball 0.00001").rerender);  // achataria: explica e nao muda
    CHECK_NEAR(session.scene.find("ball")->box.max.y, 3.5);
}

void undoRestoresObjectsColorsAndLights() {
    Session session = smallSession();
    CHECK(!execute(session, "undo").rerender);
    execute(session, "translate ball 1 0 0");
    execute(session, "color ball 0 0 1");
    execute(session, "light ambient off");
    execute(session, "translate ball 1");  // invalido: nao entra na pilha
    CHECK(session.undoStack.size() == 3);
    CHECK(execute(session, "undo").rerender);
    CHECK_NEAR(session.scene.ambientLight.x, 0.2);
    CHECK(session.lightsOff.empty());
    execute(session, "undo");
    CHECK_NEAR(session.scene.find("ball")->material.kd.x, 1.0);
    execute(session, "undo");
    CHECK_NEAR(session.scene.find("ball")->box.min.x, 1.5);
}

// Com asterisco: o nome exato e as pecas "nome_*" juntos.
void starTakesTheWholeObject() {
    Session session = smallSession();
    session.scene.add("box_lid", std::make_unique<Sphere>(Vec3(5, 5, 5), 0.5), kMaterial);
    CHECK(contains(execute(session, "translate box 1 0 0").message, "1 peca(s)"));
    CHECK(contains(execute(session, "translate box* 1 0 0").message, "2 peca(s)"));
    CHECK_NEAR(session.scene.find("box_lid")->box.min.x, 5.5);
}

void leavingTheFirstOctantIsWarned() {
    Session session = smallSession();
    CHECK(contains(execute(session, "translate box -5 0 0").message, "primeiro octante"));
}

void badInputGivesUsageInsteadOfCrashing() {
    Session session = smallSession();
    CHECK(contains(execute(session, "translate ball 1").message, "uso:"));
    CHECK(contains(execute(session, "rotate ball w 10").message, "eixo invalido"));
    CHECK(contains(execute(session, "foo").message, "desconhecido"));
    CHECK(execute(session, "# comentario").message.empty());
    CHECK(execute(session, "quit").quit);
}

void pickAndCameraCommands() {
    Session session = smallSession();
    CHECK(contains(execute(session, "pick 5 5").message, "\"ball\""));
    CHECK(execute(session, "zoom 0.5").rerender);
    CHECK_NEAR(session.camera.xmax, 0.25);
    CHECK(execute(session, "projection ortho").rerender);
    CHECK(session.camera.projection == Projection::Orthographic);
    CHECK(execute(session, "view fuga2").rerender);
    CHECK(session.camera.projection == Projection::Perspective);
}

// Nome sem match exato transforma o grupo de pecas "nome_*" junto.
void groupByPrefixMovesEveryPart() {
    Session session;
    session.scene.add("stool_leg", std::make_unique<Sphere>(Vec3(2, 1, 2), 0.2), kMaterial);
    session.scene.add("stool_seat", std::make_unique<Sphere>(Vec3(2, 2, 2), 0.3), kMaterial);
    CHECK(contains(execute(session, "translate stool 1 0 0").message, "2 peca(s)"));
    CHECK_NEAR(session.scene.find("stool_leg")->box.min.x, 2.8);
    CHECK_NEAR(session.scene.find("stool_seat")->box.min.x, 2.7);
}
}  // namespace

int main() {
    translateMovesTheObjectAndAsksForRender();
    rotateUsesTheObjectCenterAsPivot();
    rotateAcceptsAChosenPivot();
    scaleAndShearAcceptAChosenPivot();
    pivotPickUsesTheLastPickedPoint();
    moveToPutsTheBaseCenterOnThePoint();
    colorChangesTheMaterialAndKeepsTheAmbientRatio();
    lightCommandsChangeAndSwitchLights();
    sphereAcceptsShearAndNonUniformScale();
    undoRestoresObjectsColorsAndLights();
    starTakesTheWholeObject();
    leavingTheFirstOctantIsWarned();
    badInputGivesUsageInsteadOfCrashing();
    pickAndCameraCommands();
    groupByPrefixMovesEveryPart();
    return 0;
}
