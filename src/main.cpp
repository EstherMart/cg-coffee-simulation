#include <iostream>

#include "camera/Camera.h"
#include "render/Renderer.h"
#include "scene/CoffeeShop.h"

namespace {
constexpr int kImageSize = 500;
const char* const kOutputPath = "output/coffee.ppm";
const char* const kOutputPngPath = "output/coffee.png";
}  // namespace

int main() {
    const Scene scene = buildCoffeeShop();

    Camera camera;
    camera.eye = {3.3, 1.9, 5.8};
    camera.at = {3.1, 1.0, 1.5};
    camera.up = {0, 1, 0};
    camera.focalDistance = 1.0;
    camera.xmin = -0.7;
    camera.xmax = 0.7;
    camera.ymin = -0.7;
    camera.ymax = 0.7;

    const Image image = render(scene, camera, kImageSize, kImageSize);
    if (!image.writePpm(kOutputPath)) {
        std::cerr << "Erro: nao foi possivel gravar " << kOutputPath << "\n";
        return 1;
    }
    // O PNG abre em qualquer visualizador (alguns leem PPM com as cores trocadas).
    if (!image.writePng(kOutputPngPath)) {
        std::cerr << "Erro: nao foi possivel gravar " << kOutputPngPath << "\n";
        return 1;
    }
    std::cout << "Imagem gravada em " << kOutputPath << " e " << kOutputPngPath << "\n";
    return 0;
}
