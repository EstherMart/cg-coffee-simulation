#pragma once
#include "math/Vec3.h"

// Fonte luminosa pontual (1.5.1): emite igual em todas as direcoes a partir de `position`.
struct PointLight {
    Vec3 position;
    Color intensity;
};

// Fonte direcional (1.5.3): raios paralelos vindos do infinito, como o sol pela janela.
// `direction` e o sentido em que a luz viaja (da fonte para a cena); nao precisa ser unitario.
struct DirectionalLight {
    Vec3 direction;
    Color intensity;
};

// Fonte spot (1.5.2): luz pontual restrita a um cone, como uma luminaria pendente.
// Dentro do cone a intensidade cai com (cos theta)^exponent, onde theta e o angulo
// entre `direction` e o raio que sai da fonte; fora do cone (theta > cutoffDegrees) e zero.
struct SpotLight {
    Vec3 position;
    Vec3 direction;        // eixo do cone (da fonte para a cena); nao precisa ser unitario
    double cutoffDegrees;  // meia-abertura do cone, em graus
    double exponent;       // concentracao: quanto maior, mais forte no centro
    Color intensity;
};
