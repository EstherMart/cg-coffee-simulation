#include "render/Shading.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace {
// Afasta a origem dos raios secundarios da superficie para evitar auto-sombra.
constexpr double kSurfaceBias = 1e-4;
// Distancia ate uma luz direcional: no infinito, qualquer objeto no caminho faz sombra.
constexpr double kInfinity = std::numeric_limits<double>::infinity();
constexpr double kPi = 3.14159265358979323846;

// Dados do ponto atingido que todas as luzes usam.
struct SurfacePoint {
    Vec3 point;
    Vec3 normal;    // ja virada para o lado do observador
    Vec3 toViewer;  // unitario
    Color kd;       // difusa (da textura, se houver)
    Color ks;
    double shininess;
};

// Difusa + especular de Phong para uma luz vinda de `lightDir` (unitario, do ponto
// para a luz) a `distance` do ponto; zero se algum objeto fizer sombra no caminho.
Color lightContribution(const Scene& scene, const SurfacePoint& surface, const Vec3& lightDir,
                        double distance, const Color& intensity) {
    const Ray shadowRay{surface.point + surface.normal * kSurfaceBias, lightDir};
    if (scene.isOccluded(shadowRay, 0.0, distance)) return {};

    const double diffuse = std::max(0.0, dot(surface.normal, lightDir));
    const double specular = std::pow(
        std::max(0.0, dot(reflect(-lightDir, surface.normal), surface.toViewer)),
        surface.shininess);
    return hadamard(intensity, surface.kd * diffuse + surface.ks * specular);
}

// Fator da spot em [0, 1]: (cos theta)^exponent dentro do cone e 0 fora dele.
// `fromLight` e o vetor unitario da fonte para o ponto.
double spotFactor(const SpotLight& light, const Vec3& fromLight) {
    const double cosTheta = dot(normalize(light.direction), fromLight);
    const double cosCutoff = std::cos(light.cutoffDegrees * kPi / 180.0);
    if (cosTheta < cosCutoff) return 0.0;
    return std::pow(cosTheta, light.exponent);
}
}  // namespace

Color shade(const Scene& scene, const Ray& ray, const HitRecord& hit, const Material& material) {
    // Superficies sao tratadas como dupla face (paredes e quads nao tem "dentro").
    const Vec3 normal = dot(hit.normal, ray.direction) > 0 ? -hit.normal : hit.normal;

    // Com textura, a cor do ponto vem dela (kd) e o ambiente a acompanha (ka * textura).
    Color kd = material.kd;
    Color ka = material.ka;
    if (material.texture) {
        kd = material.texture->sample(hit.u, hit.v);
        ka = hadamard(material.ka, kd);
    }
    const SurfacePoint surface{hit.point, normal, -ray.direction, kd, material.ks,
                               material.shininess};

    // Ambiente (1.5.4).
    Color color = hadamard(ka, scene.ambientLight);

    // Pontual (1.5.1): direcao e distancia ate a posicao da luz.
    for (const PointLight& light : scene.lights) {
        const Vec3 toLight = light.position - hit.point;
        const double distance = length(toLight);
        color += lightContribution(scene, surface, toLight / distance, distance, light.intensity);
    }

    // Direcional (1.5.3): mesma direcao para todo ponto, luz no infinito.
    for (const DirectionalLight& light : scene.directionalLights) {
        color += lightContribution(scene, surface, -normalize(light.direction), kInfinity,
                                   light.intensity);
    }

    // Spot (1.5.2): pontual atenuada pelo angulo ao eixo do cone.
    for (const SpotLight& light : scene.spotLights) {
        const Vec3 toLight = light.position - hit.point;
        const double distance = length(toLight);
        const Vec3 lightDir = toLight / distance;
        const double factor = spotFactor(light, -lightDir);
        if (factor == 0.0) continue;  // fora do cone: nem lanca raio de sombra
        color += lightContribution(scene, surface, lightDir, distance, light.intensity * factor);
    }
    return color;
}
