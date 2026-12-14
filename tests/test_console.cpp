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

void shearOnSphereIsExplainedNotApplied() {
    Session session = smallSession();
    const CommandResult result = execute(session, "shear ball xy 0.5");
    CHECK(!result.rerender);
    CHECK(contains(result.message, "nao aceita"));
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
    shearOnSphereIsExplainedNotApplied();
    leavingTheFirstOctantIsWarned();
    badInputGivesUsageInsteadOfCrashing();
    pickAndCameraCommands();
    groupByPrefixMovesEveryPart();
    return 0;
}
