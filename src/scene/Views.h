#pragma once
#include <optional>
#include <string>
#include <vector>

#include "camera/Camera.h"

// Camera pronta da cafeteria, usada para as demonstracoes da apresentacao.
struct NamedView {
    std::string name;
    std::string description;
    Camera camera;
};

// Todas as vistas: final, zoom, pontos de fuga e projecoes.
const std::vector<NamedView>& coffeeShopViews();

// Vista pelo nome, ou std::nullopt se nao existir.
std::optional<Camera> findView(const std::string& name);
