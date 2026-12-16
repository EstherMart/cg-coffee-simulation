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
    AABB box;  // caixa da forma, recalculada em Scene::add e Scene::transformObject
    bool castsShadow = true;  // false: nao bloqueia luz (ex.: ceu atras da janela)
};

// Resultado de Scene::transformObject (fluxo esperado, sem excecao).
enum class TransformResult {
    Applied,      // transformacao aplicada
    NotFound,     // nenhum objeto com esse nome
    NotSupported  // matriz sem inversa (achataria a forma)
};

class Scene {
public:
    Color ambientLight{0.2, 0.2, 0.2};
    std::vector<PointLight> lights;                   // pontuais
    std::vector<DirectionalLight> directionalLights;  // direcionais
    std::vector<SpotLight> spotLights;                // spots

    // Adiciona um objeto e retorna um ponteiro para ele (valido enquanto a cena existir).
    // `castsShadow` = false deixa o objeto visivel, mas transparente para raios de sombra.
    const SceneObject* add(std::string name, std::unique_ptr<Shape> shape, const Material& material,
                           bool castsShadow = true);

    // Objeto mais proximo atingido pelo raio em [tMin, tMax), ou nullptr.
    const SceneObject* closestHit(const Ray& ray, double tMin, double tMax, HitRecord& hit) const;

    // Verdadeiro se algum objeto bloqueia o raio antes de `maxDistance` (raio de sombra).
    bool isOccluded(const Ray& ray, double tMin, double maxDistance) const;

    // Objeto pelo nome, ou nullptr.
    const SceneObject* find(const std::string& name) const;

    // Aplica `m` na forma do objeto e recalcula a caixa envolvente. Se a forma nao aceita `m`
    // (ex.: cisalhar uma esfera), ela passa a ser um AffineShape.
    TransformResult transformObject(const std::string& name, const Mat4& m);

    // Copia independente da cena inteira (objetos e luzes).
    Scene clone() const;

    // Troca o material do objeto; false se nao houver objeto com esse nome.
    bool setMaterial(const std::string& name, const Material& material);

    // Percorre os objetos na ordem em que foram adicionados, somente leitura.
    void forEachObject(const std::function<void(const SceneObject&)>& visit) const;

private:
    std::vector<std::unique_ptr<SceneObject>> objects_;
};
