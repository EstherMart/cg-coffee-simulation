#include "scene/Texture.h"

#include <algorithm>
#include <cmath>

namespace {
// Parte fracionaria em (0, 1]: uma aresta exata (ex.: v = 1) fica no topo da
// imagem em vez de dar a volta para o outro lado.
double wrap01(double x) {
    double f = x - std::floor(x);
    if (f == 0.0 && x > 0.0) f = 1.0;
    return f;
}

int wrapIndex(int i, int size) { return ((i % size) + size) % size; }
}  // namespace

std::shared_ptr<const Texture> Texture::load(const std::string& path, double repeatU,
                                             double repeatV, bool bilinear) {
    std::optional<Image> image = Image::read(path);
    if (!image) return nullptr;
    return std::make_shared<const Texture>(std::move(*image), repeatU, repeatV, bilinear);
}

Color Texture::sample(double u, double v) const {
    const int w = image_.width();
    const int h = image_.height();
    // Posicao em pixels; a linha 0 da imagem e o topo, mas v = 1 e o topo da textura.
    const double x = wrap01(u * repeatU_) * w;
    const double y = (1.0 - wrap01(v * repeatV_)) * h;

    if (!bilinear_) {
        return image_.at(std::min(static_cast<int>(x), w - 1), std::min(static_cast<int>(y), h - 1));
    }

    // Bilinear: os centros dos pixels ficam em coordenadas +0.5.
    const double fx = x - 0.5;
    const double fy = y - 0.5;
    const int x0 = static_cast<int>(std::floor(fx));
    const int y0 = static_cast<int>(std::floor(fy));
    const double tx = fx - x0;
    const double ty = fy - y0;

    const Color& c00 = image_.at(wrapIndex(x0, w), wrapIndex(y0, h));
    const Color& c10 = image_.at(wrapIndex(x0 + 1, w), wrapIndex(y0, h));
    const Color& c01 = image_.at(wrapIndex(x0, w), wrapIndex(y0 + 1, h));
    const Color& c11 = image_.at(wrapIndex(x0 + 1, w), wrapIndex(y0 + 1, h));
    const Color top = c00 * (1 - tx) + c10 * tx;
    const Color bottom = c01 * (1 - tx) + c11 * tx;
    return top * (1 - ty) + bottom * ty;
}
