#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>

#include "Check.h"
#include "geometry/Sphere.h"
#include "io/Image.h"
#include "render/Shading.h"
#include "scene/Material.h"
#include "scene/Scene.h"
#include "scene/Texture.h"

namespace {
std::string tempPath(const std::string& name) {
    return (std::filesystem::temp_directory_path() / name).string();
}

void checkColor(const Color& c, double r, double g, double b) {
    CHECK_NEAR(c.x, r);
    CHECK_NEAR(c.y, g);
    CHECK_NEAR(c.z, b);
}

// Imagem 2x2: linha 0 (topo) = vermelho, verde; linha 1 (base) = azul, branco.
Image quadrants() {
    Image image(2, 2);
    image.set(0, 0, {1, 0, 0});
    image.set(1, 0, {0, 1, 0});
    image.set(0, 1, {0, 0, 1});
    image.set(1, 1, {1, 1, 1});
    return image;
}

void ppmRoundTrip() {
    const std::string path = tempPath("cg_roundtrip.ppm");
    CHECK(quadrants().writePpm(path));
    const std::optional<Image> back = Image::readPpm(path);
    CHECK(back.has_value());
    CHECK(back->width() == 2 && back->height() == 2);
    checkColor(back->at(0, 0), 1, 0, 0);
    checkColor(back->at(1, 0), 0, 1, 0);
    checkColor(back->at(0, 1), 0, 0, 1);
    checkColor(back->at(1, 1), 1, 1, 1);
    std::remove(path.c_str());
}

void ppmHeaderWithComments() {
    const std::string path = tempPath("cg_comment.ppm");
    {
        std::ofstream out(path, std::ios::binary);
        out << "P6\n# feito a mao\n1 1\n# outro comentario\n255\n";
        const unsigned char pixel[3] = {255, 0, 51};
        out.write(reinterpret_cast<const char*>(pixel), 3);
    }
    const std::optional<Image> image = Image::readPpm(path);
    CHECK(image.has_value());
    checkColor(image->at(0, 0), 1.0, 0.0, 51 / 255.0);
    std::remove(path.c_str());
}

void ppmInvalidFilesAreRejected() {
    CHECK(!Image::readPpm(tempPath("nao_existe_cg.ppm")).has_value());

    const std::string path = tempPath("cg_bad.ppm");
    {
        std::ofstream out(path, std::ios::binary);
        out << "P3\n1 1\n255\n255 0 0\n";  // P3 (texto) nao e aceito
    }
    CHECK(!Image::readPpm(path).has_value());
    {
        std::ofstream out(path, std::ios::binary);
        out << "P6\n2 2\n255\n";
        out.write("\x01\x02\x03", 3);  // faltam pixels
    }
    CHECK(!Image::readPpm(path).has_value());
    std::remove(path.c_str());
}

void nearestSamplingFollowsUvConvention() {
    const Texture texture(quadrants(), 1, 1, /*bilinear=*/false);
    // v = 0 e embaixo, v = 1 e em cima (linha 0 da imagem).
    checkColor(texture.sample(0.25, 0.75), 1, 0, 0);  // esquerda, cima
    checkColor(texture.sample(0.75, 0.75), 0, 1, 0);  // direita, cima
    checkColor(texture.sample(0.25, 0.25), 0, 0, 1);  // esquerda, baixo
    checkColor(texture.sample(0.75, 0.25), 1, 1, 1);  // direita, baixo
    // Cantos exatos do quad (UV 0,0 ... 1,1) caem dentro da imagem.
    checkColor(texture.sample(0, 0), 0, 0, 1);
    checkColor(texture.sample(1, 1), 0, 1, 0);
}

void samplingWrapsAndRepeats() {
    const Texture plain(quadrants(), 1, 1, false);
    checkColor(plain.sample(1.25, 0.75), 1, 0, 0);   // u > 1 da a volta
    checkColor(plain.sample(-0.75, 0.75), 1, 0, 0);  // u < 0 tambem

    // repeatU = 2: a imagem aparece duas vezes ao longo de u.
    const Texture tiled(quadrants(), 2, 1, false);
    checkColor(tiled.sample(0.125, 0.75), 1, 0, 0);
    checkColor(tiled.sample(0.375, 0.75), 0, 1, 0);
    checkColor(tiled.sample(0.625, 0.75), 1, 0, 0);
    checkColor(tiled.sample(0.875, 0.75), 0, 1, 0);
}

void bilinearBlendsNeighbours() {
    const Texture texture(quadrants(), 1, 1, true);
    // No centro do pixel (esquerda, cima) a cor e a do pixel.
    checkColor(texture.sample(0.25, 0.75), 1, 0, 0);
    // Na fronteira entre os dois pixels de cima: media de vermelho e verde.
    checkColor(texture.sample(0.5, 0.75), 0.5, 0.5, 0);
    // No centro da imagem: media dos quatro.
    checkColor(texture.sample(0.5, 0.5), 0.5, 0.5, 0.5);
}

void loadReturnsNullForMissingFile() {
    CHECK(Texture::load(tempPath("nao_existe_cg.ppm")) == nullptr);
}

// Com textura, kd vem dela e ka e multiplicado por ela.
void shadeUsesTextureColor() {
    Scene scene;
    scene.ambientLight = {1, 1, 1};
    scene.lights.push_back({{0, 0, 10}, {1, 1, 1}});

    Image red(1, 1);
    red.set(0, 0, {1, 0, 0});
    const auto texture = std::make_shared<const Texture>(std::move(red));
    // Cor propria do material (kd) deve ser ignorada; ka = 0.5 vira 0.5 * vermelho.
    Material material{{0.5, 0.5, 0.5}, {0, 1, 0}, {0, 0, 0}, 1, texture};
    scene.add("ball", std::make_unique<Sphere>(Vec3(0, 0, 0), 1), material);

    const Ray ray{{0, 0, 5}, {0, 0, -1}};
    HitRecord hit;
    const SceneObject* object = scene.closestHit(ray, 1e-4, 1e9, hit);
    CHECK(object != nullptr);
    // Ponto (0, 0, 1), normal +z, luz em +z: difusa = 1. ambiente 0.5 + difusa 1 = 1.5 (vermelho).
    const Color color = shade(scene, ray, hit, object->material);
    checkColor(color, 1.5, 0.0, 0.0);
}

void shadeWithoutTextureIsUnchanged() {
    Scene scene;
    scene.ambientLight = {1, 1, 1};
    scene.lights.push_back({{0, 0, 10}, {1, 1, 1}});
    const Material material{{0.1, 0.1, 0.1}, {0, 0.5, 0}, {0, 0, 0}, 1};
    scene.add("ball", std::make_unique<Sphere>(Vec3(0, 0, 0), 1), material);

    const Ray ray{{0, 0, 5}, {0, 0, -1}};
    HitRecord hit;
    const SceneObject* object = scene.closestHit(ray, 1e-4, 1e9, hit);
    checkColor(shade(scene, ray, hit, object->material), 0.1, 0.6, 0.1);
}
}  // namespace

int main() {
    ppmRoundTrip();
    ppmHeaderWithComments();
    ppmInvalidFilesAreRejected();
    nearestSamplingFollowsUvConvention();
    samplingWrapsAndRepeats();
    bilinearBlendsNeighbours();
    loadReturnsNullForMissingFile();
    shadeUsesTextureColor();
    shadeWithoutTextureIsUnchanged();
    return 0;
}
