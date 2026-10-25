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
