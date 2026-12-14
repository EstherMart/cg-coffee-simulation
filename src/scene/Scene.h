#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "geometry/Shape.h"
#include "lighting/Light.h"
#include "scene/Material.h"

struct SceneObject {
    std::string name;
    std::unique_ptr<Shape> shape;
    Material material;
    AABB box;  // caixa da forma, calculada em Scene::add (a forma nao muda depois)
    bool castsShadow = true;  // false: nao bloqueia luz (ex.: ceu atras da janela)
};

class Scene {
public:
    Color ambientLight{0.2, 0.2, 0.2};
    std::vector<PointLight> lights;                   // pontuais (1.5.1)
    std::vector<DirectionalLight> directionalLights;  // direcionais (1.5.3)
    std::vector<SpotLight> spotLights;                // spots (1.5.2)

    // Adiciona um objeto e retorna um ponteiro para ele (valido enquanto a cena existir).
    // `castsShadow` = false deixa o objeto visivel, mas transparente para raios de sombra.
    const SceneObject* add(std::string name, std::unique_ptr<Shape> shape, const Material& material,
                           bool castsShadow = true);

    // Objeto mais proximo atingido pelo raio em [tMin, tMax), ou nullptr.
    const SceneObject* closestHit(const Ray& ray, double tMin, double tMax, HitRecord& hit) const;

    // Verdadeiro se algum objeto bloqueia o raio antes de `maxDistance` (raio de sombra).
    bool isOccluded(const Ray& ray, double tMin, double maxDistance) const;

    // Percorre os objetos na ordem em que foram adicionados, somente leitura.
    void forEachObject(const std::function<void(const SceneObject&)>& visit) const;

private:
    std::vector<std::unique_ptr<SceneObject>> objects_;
};
