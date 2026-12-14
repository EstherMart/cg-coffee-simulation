#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "Check.h"
#include "io/Image.h"

namespace {
std::vector<unsigned char> readAll(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    return std::vector<unsigned char>(std::istreambuf_iterator<char>(file), {});
}

std::uint32_t be32(const std::vector<unsigned char>& b, std::size_t at) {
    return (std::uint32_t(b[at]) << 24) | (std::uint32_t(b[at + 1]) << 16) |
           (std::uint32_t(b[at + 2]) << 8) | b[at + 3];
}

// Imagem de gradiente: pixel (c, r) = (c, r, c + r) em bytes.
Image gradient(int width, int height) {
    Image image(width, height);
    for (int r = 0; r < height; ++r) {
        for (int c = 0; c < width; ++c) {
            image.set(c, r, Color((c % 256) / 255.0, (r % 256) / 255.0, ((c + r) % 256) / 255.0));
        }
    }
    return image;
}

// Decodifica o PNG que o proprio programa gera (zlib "stored") e confere tudo:
// assinatura, IHDR, ordem dos blocos, tamanhos dos blocos, Adler-32 e os pixels.
void checkPng(int width, int height) {
    const std::string path =
        (std::filesystem::temp_directory_path() / "cg_test.png").string();
    CHECK(gradient(width, height).writePng(path));
    const std::vector<unsigned char> png = readAll(path);
    std::remove(path.c_str());

    const unsigned char signature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    CHECK(png.size() > 8 + 25 + 12);
    for (int i = 0; i < 8; ++i) CHECK(png[i] == signature[i]);

    // IHDR: tamanho 13, largura, altura, 8 bits, tipo de cor 2 (RGB).
    CHECK(be32(png, 8) == 13);
    CHECK(std::string(png.begin() + 12, png.begin() + 16) == "IHDR");
    CHECK(be32(png, 16) == std::uint32_t(width));
    CHECK(be32(png, 20) == std::uint32_t(height));
    CHECK(png[24] == 8 && png[25] == 2 && png[26] == 0 && png[27] == 0 && png[28] == 0);

    // Fecha com IEND (o CRC de um IEND vazio e sempre AE 42 60 82).
    const unsigned char iend[12] = {0, 0, 0, 0, 'I', 'E', 'N', 'D', 0xAE, 0x42, 0x60, 0x82};
    for (int i = 0; i < 12; ++i) CHECK(png[png.size() - 12 + i] == iend[i]);

    // Unico IDAT entre o IHDR (termina em 33) e o IEND.
    const std::size_t idat = 33;
    const std::uint32_t idatSize = be32(png, idat);
    CHECK(std::string(png.begin() + idat + 4, png.begin() + idat + 8) == "IDAT");
    CHECK(idat + 12 + idatSize + 12 == png.size());

    // zlib: cabecalho 78 01 valido (multiplo de 31) e blocos stored.
    std::size_t at = idat + 8;
    CHECK(png[at] == 0x78 && ((png[at] << 8) | png[at + 1]) % 31 == 0);
    at += 2;
    std::vector<unsigned char> raw;
    for (bool last = false; !last;) {
        last = png[at] == 1;
        CHECK(png[at] == 0 || png[at] == 1);
        const std::size_t size = png[at + 1] | (png[at + 2] << 8);
        CHECK(std::size_t(png[at + 3] | (png[at + 4] << 8)) == (~size & 0xFFFF));  // NLEN
        raw.insert(raw.end(), png.begin() + at + 5, png.begin() + at + 5 + size);
        at += 5 + size;
    }

    std::uint32_t a = 1, b = 0;
    for (unsigned char byte : raw) {
        a = (a + byte) % 65521;
        b = (b + a) % 65521;
    }
    CHECK(be32(png, at) == ((b << 16) | a));

    // Pixels: um byte de filtro 0 por linha e depois RGB.
    CHECK(raw.size() == std::size_t(height) * (1 + width * 3));
    for (int r = 0; r < height; ++r) {
        const std::size_t row = std::size_t(r) * (1 + width * 3);
        CHECK(raw[row] == 0);
        for (int c = 0; c < width; ++c) {
            CHECK(raw[row + 1 + c * 3] == c % 256);
            CHECK(raw[row + 2 + c * 3] == r % 256);
            CHECK(raw[row + 3 + c * 3] == (c + r) % 256);
        }
    }
}

void smallImage() { checkPng(3, 2); }
void imageSpanningSeveralStoredBlocks() { checkPng(300, 100); }  // ~90 KB: 2 blocos
void oneByOne() { checkPng(1, 1); }

void unwritablePathReturnsFalse() {
    CHECK(!gradient(2, 2).writePng((std::filesystem::temp_directory_path() / "nao" / "existe" / "x.png").string()));
}
}  // namespace

int main() {
    smallImage();
    imageSpanningSeveralStoredBlocks();
    oneByOne();
    unwritablePathReturnsFalse();
    return 0;
}
