#include "ui/Pick.h"

namespace {
// Mesmos limites do Renderer, para o pick "ver" exatamente o que esta na imagem.
constexpr double kMinDistance = 1e-4;
constexpr double kMaxDistance = 1e9;
}  // namespace

std::optional<PickResult> pick(const Scene& scene, const Camera& camera, int column, int row,
                               int width, int height) {
    if (column < 0 || row < 0 || column >= width || row >= height) return std::nullopt;

    const Ray ray = camera.rayThrough(column, row, width, height);
    HitRecord hit;
    const SceneObject* object = scene.closestHit(ray, kMinDistance, kMaxDistance, hit);
    if (!object) return std::nullopt;
    return PickResult{object->name, hit.point, hit.t};
}
