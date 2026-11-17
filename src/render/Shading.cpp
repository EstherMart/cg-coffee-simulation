#include "render/Shading.h"

#include <algorithm>

namespace {
// Afasta a origem dos raios secundarios da superficie para evitar auto-sombra.
constexpr double kSurfaceBias = 1e-4;
}  // namespace

Color shade(const Scene& scene, const Ray& ray, const HitRecord& hit, const Material& material) {
    // Superficies sao tratadas como dupla face (paredes e quads nao tem "dentro").
    const Vec3 normal = dot(hit.normal, ray.direction) > 0 ? -hit.normal : hit.normal;
    const Vec3 toViewer = -ray.direction;

    // Com textura, a cor do ponto vem dela (kd) e o ambiente a acompanha (ka * textura).
    Color kd = material.kd;
    Color ka = material.ka;
    if (material.texture) {
        kd = material.texture->sample(hit.u, hit.v);
        ka = hadamard(material.ka, kd);
    }

    Color color = hadamard(ka, scene.ambientLight);

    for (const PointLight& light : scene.lights) {
        const Vec3 toLight = light.position - hit.point;
        const double distance = length(toLight);
        const Vec3 lightDir = toLight / distance;

        const Ray shadowRay{hit.point + normal * kSurfaceBias, lightDir};
        if (scene.isOccluded(shadowRay, 0.0, distance)) continue;

        const double diffuse = std::max(0.0, dot(normal, lightDir));
        const double specular =
            std::pow(std::max(0.0, dot(reflect(-lightDir, normal), toViewer)), material.shininess);

        color += hadamard(light.intensity,
                          kd * diffuse + material.ks * specular);
    }
    return color;
}
