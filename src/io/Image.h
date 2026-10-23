#pragma once
#include <string>
#include <vector>

#include "math/Vec3.h"

// Imagem RGB com componentes em [0, 1].
class Image {
public:
    Image(int width, int height) : width_(width), height_(height), pixels_(width * height) {}

    int width() const { return width_; }
    int height() const { return height_; }
    void set(int column, int row, const Color& color) { pixels_[row * width_ + column] = color; }

    // Grava em formato PPM (P6). Retorna false se nao conseguir abrir o arquivo.
    bool writePpm(const std::string& path) const;

private:
    int width_;
    int height_;
    std::vector<Color> pixels_;
};
