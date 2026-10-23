#include "render/Renderer.h"

#include "render/Shading.h"

namespace {
constexpr double kMinDistance = 1e-4;
constexpr double kMaxDistance = 1e9;
const Color kBackground{0.05, 0.05, 0.07};
}  // namespace

Image render(const Scene& scene, const Camera& camera, int width, int height) {
    Image image(width, height);
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            const Ray ray = camera.rayThrough(column, row, width, height);

            HitRecord hit;
            const SceneObject* object = scene.closestHit(ray, kMinDistance, kMaxDistance, hit);
            image.set(column, row, object ? shade(scene, ray, hit, object->material) : kBackground);
        }
    }
    return image;
}
