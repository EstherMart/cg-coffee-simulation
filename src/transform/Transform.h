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

// Cisalhamento (1.4.4) por pares de eixos: em shearAB(k) a coordenada A e
// deslocada por k vezes a coordenada B; as outras duas ficam iguais.
//   shearXY(k): x' = x + k y      shearXZ(k): x' = x + k z
//   shearYX(k): y' = y + k x      shearYZ(k): y' = y + k z
//   shearZX(k): z' = z + k x      shearZY(k): z' = z + k y
// O plano de referencia B = 0 nao se move (ex.: shearXY(1) leva (0, 1, 0) em
// (1, 1, 0) e mantem fixo o plano y = 0). Preserva volume (det = 1) e se desfaz
// com o fator oposto. Nao preserva a forma: so malhas aceitam (esfera,
// cilindro e cone lancam std::invalid_argument).
Mat4 shearXY(double k);
Mat4 shearXZ(double k);
Mat4 shearYX(double k);
Mat4 shearYZ(double k);
Mat4 shearZX(double k);
Mat4 shearZY(double k);

// Espelho (1.4.5) em relacao ao plano que passa por `point` com normal `normal`
// (qualquer comprimento nao nulo): p' = p - 2 ((p - point) . n) n, n unitaria.
// Pontos sobre o plano ficam fixos, aplicar duas vezes volta ao original e
// det = -1. E rigido, entao esfera, cilindro e cone aceitam; malhas reordenam
// as faces para a normal continuar para fora. Lanca std::invalid_argument se
// a normal for nula.
Mat4 mirror(const Vec3& point, const Vec3& normal);
