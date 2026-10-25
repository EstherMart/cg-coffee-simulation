#include "Check.h"
#include "transform/Transform.h"

namespace {
void checkVec3Near(const Vec3& a, const Vec3& b) {
    CHECK_NEAR(a.x, b.x);
    CHECK_NEAR(a.y, b.y);
    CHECK_NEAR(a.z, b.z);
}

// Criterio #4: translacao move pontos e nao altera vetores.
void translateMovesPointsNotVectors() {
    const Mat4 t = translate(1, -2, 3);
    checkVec3Near(t.applyToPoint({4, 5, 6}), {5, 3, 9});
    checkVec3Near(t.applyToVector({4, 5, 6}), {4, 5, 6});
    checkVec3Near(translate(Vec3(1, -2, 3)).applyToPoint({0, 0, 0}), {1, -2, 3});
}

// Criterio #4: escala multiplica cada coordenada pelo fator correspondente.
void scaleMultipliesEachCoordinate() {
    const Mat4 s = scale(2, 3, -0.5);
    checkVec3Near(s.applyToPoint({1, 2, 4}), {2, 6, -2});
    checkVec3Near(s.applyToVector({1, 2, 4}), {2, 6, -2});
    checkVec3Near(scale(3).applyToPoint({1, -1, 2}), {3, -3, 6});
}

// Criterio #4: translate * scale aplica primeiro a escala.
void translateTimesScaleScalesFirst() {
    const Mat4 m = translate(10, 0, 0) * scale(2, 2, 2);
    checkVec3Near(m.applyToPoint({1, 1, 1}), {12, 2, 2});  // (1*2 + 10, 1*2, 1*2)
    // Na ordem oposta a translacao tambem seria escalada: (1 + 10) * 2 = 22.
    checkVec3Near((scale(2, 2, 2) * translate(10, 0, 0)).applyToPoint({1, 1, 1}), {22, 2, 2});
}
}  // namespace

int main() {
    translateMovesPointsNotVectors();
    scaleMultipliesEachCoordinate();
    translateTimesScaleScalesFirst();
    return 0;
}
