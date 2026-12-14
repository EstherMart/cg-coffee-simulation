#pragma once
#include <optional>
#include <string>

#include "camera/Camera.h"
#include "scene/Scene.h"

// Resultado do pick: objeto visivel no pixel e onde o raio o atingiu.
struct PickResult {
    std::string name;
    Vec3 point;       // ponto atingido, em coordenadas do mundo
    double distance;  // t do raio primario
};

// Lanca o mesmo raio primario do render pelo pixel (column, row) e devolve o
// objeto mais proximo, ou std::nullopt se o pixel mostrar o fundo.
std::optional<PickResult> pick(const Scene& scene, const Camera& camera, int column, int row,
                               int width, int height);
