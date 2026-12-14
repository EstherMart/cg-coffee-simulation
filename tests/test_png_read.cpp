#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "Check.h"
#include "PngSamples.h"
#include "io/Image.h"

namespace {
std::string tempPath(const std::string& name) {
    return (std::filesystem::temp_directory_path() / name).string();
}

void writeBytes(const std::string& path, const std::vector<unsigned char>& bytes) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
}

unsigned char byteOf(double channel) { return static_cast<unsigned char>(channel * 255.0 + 0.5); }

unsigned char gradient(int x, int y, int c) {
    return static_cast<unsigned char>(c == 0 ? (x * 10 + y) % 256 : (y * 15 + c * 40 + x) % 256);
}

// Confere cada pixel da imagem lida com o RGB esperado.
bool matches(const Image& image, const png_samples::Sample& sample) {
    if (image.width() != sample.width || image.height() != sample.height) return false;
    for (int y = 0; y < sample.height; ++y) {
        for (int x = 0; x < sample.width; ++x) {
            const Color& c = image.at(x, y);
            const unsigned char got[3] = {byteOf(c.x), byteOf(c.y), byteOf(c.z)};
            for (int k = 0; k < 3; ++k) {
                const unsigned char want =
                    sample.mode == 'g' ? gradient(x, y, k) : sample.rgb[(y * sample.width + x) * 3 + k];
                if (got[k] != want) {
                    std::fprintf(stderr, "  %s: pixel (%d,%d) canal %d: %d, esperado %d\n", sample.name,
                                 x, y, k, got[k], want);
                    return false;
                }
            }
        }
    }
    return true;
}


void everySampleDecodesToTheExpectedPixels() {
    for (const png_samples::Sample& sample : png_samples::kSamples) {
        const std::string path = tempPath("cg_sample.png");
        writeBytes(path, std::vector<unsigned char>(sample.png, sample.png + sample.pngSize));
        const std::optional<Image> image = Image::readPng(path);
        if (sample.mode == 'x') {
            if (image.has_value()) std::fprintf(stderr, "  %s: devia ser recusada\n", sample.name);
            CHECK(!image.has_value());
        } else {
            if (!image.has_value()) std::fprintf(stderr, "  %s: nao foi lida\n", sample.name);
            CHECK(image.has_value());
            CHECK(matches(*image, sample));
        }
        std::remove(path.c_str());
    }
}

// O PNG que o proprio programa grava (varios blocos stored) volta igual.
void writePngThenReadPngRoundTrips() {
    Image image(300, 100);
    for (int y = 0; y < 100; ++y) {
        for (int x = 0; x < 300; ++x) {
            image.set(x, y, Color((x % 256) / 255.0, (y % 256) / 255.0, ((x + y) % 256) / 255.0));
        }
    }
    const std::string path = tempPath("cg_roundtrip.png");
    CHECK(image.writePng(path));
    const std::optional<Image> back = Image::readPng(path);
    CHECK(back.has_value());
    CHECK(back->width() == 300 && back->height() == 100);
    for (int y = 0; y < 100; ++y) {
        for (int x = 0; x < 300; ++x) {
            CHECK(byteOf(back->at(x, y).x) == byteOf(image.at(x, y).x));
            CHECK(byteOf(back->at(x, y).y) == byteOf(image.at(x, y).y));
            CHECK(byteOf(back->at(x, y).z) == byteOf(image.at(x, y).z));
        }
    }
    std::remove(path.c_str());
}

// Image::read escolhe PNG ou PPM pelo conteudo do arquivo.
void readPicksTheFormatFromTheFileContent() {
    Image image(2, 1);
    image.set(0, 0, {1, 0, 0});
    image.set(1, 0, {0, 0, 1});

    // Nome "errado" de proposito: so o conteudo conta.
    const std::string png = tempPath("cg_dispatch_png.ppm");
    const std::string ppm = tempPath("cg_dispatch_ppm.png");
    CHECK(image.writePng(png));
    CHECK(image.writePpm(ppm));
    for (const std::string& path : {png, ppm}) {
        const std::optional<Image> back = Image::read(path);
        CHECK(back.has_value());
        CHECK(back->width() == 2 && back->height() == 1);
        CHECK(byteOf(back->at(0, 0).x) == 255 && byteOf(back->at(1, 0).z) == 255);
        std::remove(path.c_str());
    }

    const std::string junk = tempPath("cg_junk.png");
    writeBytes(junk, {'h', 'e', 'l', 'l', 'o'});
    CHECK(!Image::read(junk).has_value());
    CHECK(!Image::read(tempPath("nao_existe_cg.png")).has_value());
    std::remove(junk.c_str());
}

void corruptedPngsAreRejected() {
    const png_samples::Sample& sample = png_samples::kSamples[0];
    const std::vector<unsigned char> good(sample.png, sample.png + sample.pngSize);
    const std::string path = tempPath("cg_corrupt.png");
    auto reads = [&](const std::vector<unsigned char>& bytes) {
        writeBytes(path, bytes);
        return Image::readPng(path).has_value();
    };
    CHECK(reads(good));

    std::vector<unsigned char> badSignature = good;
    badSignature[1] = 'X';
    CHECK(!reads(badSignature));

    // So o campo de CRC muda (dados intactos): o leitor precisa conferi-lo.
    // IHDR: bytes 8..11 tamanho, 12..15 tipo, 16..28 dados, 29..32 CRC.
    std::vector<unsigned char> badHeaderCrc = good;
    badHeaderCrc[29] ^= 0x01;
    CHECK(!reads(badHeaderCrc));
    std::vector<unsigned char> badIdatCrc = good;
    badIdatCrc[badIdatCrc.size() - 12 - 4] ^= 0x01;  // CRC do IDAT, logo antes do IEND (12 bytes)
    CHECK(!reads(badIdatCrc));

    std::vector<unsigned char> badHeaderData = good;
    badHeaderData[20] ^= 0xFF;  // dados do IHDR alterados: o CRC deixa de bater
    CHECK(!reads(badHeaderData));

    std::vector<unsigned char> badData = good;
    badData[badData.size() - 20] ^= 0x55;  // dentro do IDAT
    CHECK(!reads(badData));

    CHECK(!reads(std::vector<unsigned char>(good.begin(), good.end() - 12)));  // sem IEND
    CHECK(!reads(std::vector<unsigned char>(good.begin(), good.begin() + 40)));  // cortado no meio
    CHECK(!reads({}));
    std::remove(path.c_str());
}
}  // namespace

int main() {
    everySampleDecodesToTheExpectedPixels();
    writePngThenReadPngRoundTrips();
    readPicksTheFormatFromTheFileContent();
    corruptedPngsAreRejected();
    return 0;
}
