#pragma once
#include "math/Mat4.h"

// Funcoes livres que montam matrizes de transformacao (requisito 1.4).
// Convencao: vetores-coluna (M * p); em translate(...) * scale(...) a escala
// e aplicada primeiro.

// Translacao (1.4.1): move pontos e nao altera vetores.
Mat4 translate(double dx, double dy, double dz);
Mat4 translate(const Vec3& offset);

// Escala (1.4.3) em relacao a origem.
Mat4 scale(double sx, double sy, double sz);
Mat4 scale(double s);  // uniforme

// Rotacao (1.4.2) em torno dos eixos coordenados, angulo em graus.
// Regra da mao direita: angulo positivo gira no sentido anti-horario visto
// do lado positivo do eixo (ex.: rotateZ(90) leva +X em +Y).
Mat4 rotateX(double degrees);
Mat4 rotateY(double degrees);
Mat4 rotateZ(double degrees);

// Rotacao (1.4.2) de `degrees` em torno de um eixo arbitrario, via quaternio.
// O eixo tem a direcao `axis` (qualquer comprimento nao nulo) e passa por
// `pivot`: translada o pivo para a origem, gira e volta. Mesma regra da mao
// direita de rotateX/Y/Z. Lanca std::invalid_argument se o eixo for nulo.
Mat4 rotateAround(const Vec3& axis, double degrees, const Vec3& pivot = Vec3());
