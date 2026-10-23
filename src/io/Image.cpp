#include "io/Image.h"

#include <algorithm>
#include <fstream>

namespace {
unsigned char toByte(double channel) {
    return static_cast<unsigned char>(std::clamp(channel, 0.0, 1.0) * 255.0 + 0.5);
}
}  // namespace

bool Image::writePpm(const std::string& path) const {
    std::ofstream file(path, std::ios::binary);
    if (!file) return false;

    file << "P6\n" << width_ << ' ' << height_ << "\n255\n";
    for (const Color& pixel : pixels_) {
        const unsigned char rgb[3] = {toByte(pixel.x), toByte(pixel.y), toByte(pixel.z)};
        file.write(reinterpret_cast<const char*>(rgb), 3);
    }
    return static_cast<bool>(file);
}
