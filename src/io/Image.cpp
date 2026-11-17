#include "io/Image.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "io/Zlib.h"

namespace {
unsigned char toByte(double channel) {
    return static_cast<unsigned char>(std::clamp(channel, 0.0, 1.0) * 255.0 + 0.5);
}

// Le o proximo numero inteiro do cabecalho PPM, pulando espacos e comentarios.
bool readHeaderInt(std::istream& in, int& value) {
    int c = in.peek();
    while (c != EOF) {
        if (std::isspace(c)) {
            in.get();
        } else if (c == '#') {
            while (c != EOF && c != '\n') c = in.get();  // descarta ate o fim da linha
        } else {
            break;
        }
        c = in.peek();
    }
    return static_cast<bool>(in >> value);
}

// ---- PNG ----

// CRC-32 (polinomio 0xEDB88320) exigido por cada bloco do PNG.
std::uint32_t crc32(const unsigned char* data, std::size_t size) {
    static const auto table = [] {
        std::array<std::uint32_t, 256> t{};
        for (std::uint32_t n = 0; n < 256; ++n) {
            std::uint32_t c = n;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            t[n] = c;
        }
        return t;
    }();
    std::uint32_t crc = 0xFFFFFFFFu;
    for (std::size_t i = 0; i < size; ++i) crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

void appendBigEndian32(std::vector<unsigned char>& out, std::uint32_t value) {
    for (int shift = 24; shift >= 0; shift -= 8) out.push_back((value >> shift) & 0xFF);
}

// Bloco PNG: tamanho, tipo (4 letras), dados e CRC do tipo + dados.
void appendChunk(std::vector<unsigned char>& out, const char type[4],
                 const std::vector<unsigned char>& data) {
    appendBigEndian32(out, static_cast<std::uint32_t>(data.size()));
    const std::size_t start = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), data.begin(), data.end());
    appendBigEndian32(out, crc32(&out[start], out.size() - start));
}

// Fluxo zlib sem compressao: cabecalho, blocos "stored" de ate 65535 bytes, Adler-32.
std::vector<unsigned char> zlibStored(const std::vector<unsigned char>& raw) {
    constexpr std::size_t kMaxBlock = 65535;
    std::vector<unsigned char> out = {0x78, 0x01};
    std::size_t pos = 0;
    do {
        const std::size_t size = std::min(kMaxBlock, raw.size() - pos);
        const bool last = pos + size == raw.size();
        out.push_back(last ? 1 : 0);  // BFINAL, BTYPE = 00 (stored)
        out.push_back(size & 0xFF);
        out.push_back((size >> 8) & 0xFF);
        out.push_back(~size & 0xFF);
        out.push_back((~size >> 8) & 0xFF);
        out.insert(out.end(), raw.begin() + pos, raw.begin() + pos + size);
        pos += size;
    } while (pos < raw.size());
    appendBigEndian32(out, adler32(raw.data(), raw.size()));
    return out;
}

// ---- Leitura de PNG ----

std::uint32_t readBigEndian32(const unsigned char* p) {
    return (std::uint32_t(p[0]) << 24) | (std::uint32_t(p[1]) << 16) | (std::uint32_t(p[2]) << 8) | p[3];
}

int pngChannels(int colorType) {
    switch (colorType) {
        case 0: return 1;  // cinza
        case 2: return 3;  // RGB
        case 3: return 1;  // indice na paleta
        case 4: return 2;  // cinza + alfa
        case 6: return 4;  // RGB + alfa
        default: return 0;
    }
}

bool pngDepthIsValid(int colorType, int depth) {
    switch (colorType) {
        case 0: return depth == 1 || depth == 2 || depth == 4 || depth == 8 || depth == 16;
        case 3: return depth == 1 || depth == 2 || depth == 4 || depth == 8;
        default: return depth == 8 || depth == 16;
    }
}

int paeth(int a, int b, int c) {
    const int p = a + b - c;
    const int pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
    if (pa <= pb && pa <= pc) return a;
    return pb <= pc ? b : c;
}

// Desfaz o filtro de uma linha (a linha anterior, ja desfeita, e `previous`).
bool unfilterRow(int filter, unsigned char* row, const unsigned char* previous,
                 std::size_t size, std::size_t bytesPerPixel) {
    for (std::size_t i = 0; i < size; ++i) {
        const int a = i >= bytesPerPixel ? row[i - bytesPerPixel] : 0;
        const int b = previous ? previous[i] : 0;
        const int c = (previous && i >= bytesPerPixel) ? previous[i - bytesPerPixel] : 0;
        int predictor = 0;
        switch (filter) {
            case 0: predictor = 0; break;
            case 1: predictor = a; break;
            case 2: predictor = b; break;
            case 3: predictor = (a + b) / 2; break;
            case 4: predictor = paeth(a, b, c); break;
            default: return false;
        }
        row[i] = static_cast<unsigned char>(row[i] + predictor);
    }
    return true;
}

// Amostra numero `index` de uma linha, em [0, 1]. Com 16 bits usa so o byte alto.
double pngSample(const unsigned char* row, std::size_t index, int depth) {
    if (depth == 8) return row[index] / 255.0;
    if (depth == 16) return row[index * 2] / 255.0;
    const std::size_t bit = index * depth;
    const int shift = 8 - depth - static_cast<int>(bit % 8);
    const int maxValue = (1 << depth) - 1;
    return ((row[bit / 8] >> shift) & maxValue) / static_cast<double>(maxValue);
}

// Indice da paleta (so profundidades de 1 a 8 bits).
int pngPaletteIndex(const unsigned char* row, std::size_t index, int depth) {
    if (depth == 8) return row[index];
    const std::size_t bit = index * depth;
    const int shift = 8 - depth - static_cast<int>(bit % 8);
    return (row[bit / 8] >> shift) & ((1 << depth) - 1);
}
}  // namespace

bool Image::writePng(const std::string& path) const {
    // Cada linha de pixels comeca com um byte de filtro (0 = nenhum).
    std::vector<unsigned char> raw;
    raw.reserve(static_cast<std::size_t>(height_) * (1 + width_ * 3));
    for (int row = 0; row < height_; ++row) {
        raw.push_back(0);
        for (int column = 0; column < width_; ++column) {
            const Color& pixel = pixels_[row * width_ + column];
            raw.push_back(toByte(pixel.x));
            raw.push_back(toByte(pixel.y));
            raw.push_back(toByte(pixel.z));
        }
    }

    std::vector<unsigned char> header;  // IHDR
    appendBigEndian32(header, static_cast<std::uint32_t>(width_));
    appendBigEndian32(header, static_cast<std::uint32_t>(height_));
    header.insert(header.end(), {8, 2, 0, 0, 0});  // 8 bits, RGB, sem filtro/interlace especiais

    std::vector<unsigned char> png = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    appendChunk(png, "IHDR", header);
    appendChunk(png, "IDAT", zlibStored(raw));
    appendChunk(png, "IEND", {});

    std::ofstream file(path, std::ios::binary);
    if (!file) return false;
    file.write(reinterpret_cast<const char*>(png.data()), static_cast<std::streamsize>(png.size()));
    return static_cast<bool>(file);
}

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

std::optional<Image> Image::readPpm(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return std::nullopt;

    char magic[2] = {};
    file.read(magic, 2);
    if (!file || magic[0] != 'P' || magic[1] != '6') return std::nullopt;

    int width = 0, height = 0, maxValue = 0;
    if (!readHeaderInt(file, width) || !readHeaderInt(file, height) ||
        !readHeaderInt(file, maxValue)) {
        return std::nullopt;
    }
    if (width <= 0 || height <= 0 || maxValue != 255) return std::nullopt;
    file.get();  // exatamente um espaco em branco separa o cabecalho dos pixels

    std::vector<unsigned char> bytes(static_cast<std::size_t>(width) * height * 3);
    file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (static_cast<std::size_t>(file.gcount()) != bytes.size()) return std::nullopt;

    Image image(width, height);
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            const unsigned char* rgb = &bytes[(static_cast<std::size_t>(row) * width + column) * 3];
            image.set(column, row, Color(rgb[0] / 255.0, rgb[1] / 255.0, rgb[2] / 255.0));
        }
    }
    return image;
}

std::optional<Image> Image::read(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return std::nullopt;
    unsigned char magic[2] = {};
    file.read(reinterpret_cast<char*>(magic), 2);
    if (file.gcount() < 2) return std::nullopt;
    file.close();
    if (magic[0] == 0x89 && magic[1] == 'P') return readPng(path);
    if (magic[0] == 'P' && magic[1] == '6') return readPpm(path);
    return std::nullopt;
}

std::optional<Image> Image::readPng(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return std::nullopt;
    const std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(file)),
                                           std::istreambuf_iterator<char>());

    static const unsigned char kSignature[8] = {0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A};
    if (bytes.size() < 8 || !std::equal(kSignature, kSignature + 8, bytes.begin())) {
        return std::nullopt;
    }

    // Percorre os blocos: tamanho, tipo, dados e CRC (do tipo + dados).
    bool haveHeader = false, haveEnd = false;
    std::uint32_t width = 0, height = 0;
    int depth = 0, colorType = 0;
    std::vector<unsigned char> palette, compressed;

    std::size_t pos = 8;
    while (!haveEnd && pos + 12 <= bytes.size()) {
        const std::uint32_t length = readBigEndian32(&bytes[pos]);
        if (length > bytes.size() - pos - 12) return std::nullopt;
        const unsigned char* type = &bytes[pos + 4];
        const unsigned char* body = &bytes[pos + 8];
        if (readBigEndian32(body + length) != crc32(type, length + 4)) return std::nullopt;

        const std::string name(reinterpret_cast<const char*>(type), 4);
        if (name == "IHDR") {
            if (haveHeader || length != 13) return std::nullopt;
            width = readBigEndian32(body);
            height = readBigEndian32(body + 4);
            depth = body[8];
            colorType = body[9];
            const bool methodsOk = body[10] == 0 && body[11] == 0;  // compressao e filtro padrao
            const bool interlaced = body[12] != 0;                   // Adam7: nao suportado
            if (!methodsOk || interlaced) return std::nullopt;
            haveHeader = true;
        } else if (!haveHeader) {
            return std::nullopt;  // IHDR precisa ser o primeiro bloco
        } else if (name == "PLTE") {
            if (length == 0 || length % 3 != 0 || length > 768) return std::nullopt;
            palette.assign(body, body + length);
        } else if (name == "IDAT") {
            compressed.insert(compressed.end(), body, body + length);
        } else if (name == "IEND") {
            haveEnd = true;
        }
        pos += 12 + length;
    }
    if (!haveHeader || !haveEnd || compressed.empty()) return std::nullopt;

    constexpr std::uint32_t kMaxSide = 16384;
    const int channels = pngChannels(colorType);
    if (width == 0 || height == 0 || width > kMaxSide || height > kMaxSide) return std::nullopt;
    if (channels == 0 || !pngDepthIsValid(colorType, depth)) return std::nullopt;
    if (colorType == 3 && palette.empty()) return std::nullopt;

    // Cada linha: 1 byte de filtro + os pixels empacotados.
    const std::size_t bitsPerPixel = static_cast<std::size_t>(channels) * depth;
    const std::size_t rowBytes = (width * bitsPerPixel + 7) / 8;
    const std::size_t bytesPerPixel = std::max<std::size_t>(1, bitsPerPixel / 8);
    const std::size_t expected = (rowBytes + 1) * height;

    std::optional<std::vector<unsigned char>> inflated =
        zlibDecompress(compressed.data(), compressed.size(), expected);
    if (!inflated || inflated->size() != expected) return std::nullopt;
    std::vector<unsigned char>& raw = *inflated;

    for (std::uint32_t y = 0; y < height; ++y) {
        unsigned char* line = &raw[y * (rowBytes + 1)];
        const unsigned char* previous = y > 0 ? line - (rowBytes + 1) + 1 : nullptr;
        if (!unfilterRow(line[0], line + 1, previous, rowBytes, bytesPerPixel)) return std::nullopt;
    }

    Image image(static_cast<int>(width), static_cast<int>(height));
    for (std::uint32_t y = 0; y < height; ++y) {
        const unsigned char* row = &raw[y * (rowBytes + 1) + 1];
        for (std::uint32_t x = 0; x < width; ++x) {
            Color color;
            if (colorType == 3) {
                const std::size_t entry = static_cast<std::size_t>(pngPaletteIndex(row, x, depth));
                if ((entry + 1) * 3 > palette.size()) return std::nullopt;
                color = Color(palette[entry * 3] / 255.0, palette[entry * 3 + 1] / 255.0,
                              palette[entry * 3 + 2] / 255.0);
            } else if (colorType == 0 || colorType == 4) {  // cinza (o alfa e ignorado)
                const double g = pngSample(row, static_cast<std::size_t>(x) * channels, depth);
                color = Color(g, g, g);
            } else {  // RGB ou RGBA (o alfa e ignorado)
                const std::size_t first = static_cast<std::size_t>(x) * channels;
                color = Color(pngSample(row, first, depth), pngSample(row, first + 1, depth),
                              pngSample(row, first + 2, depth));
            }
            image.set(static_cast<int>(x), static_cast<int>(y), color);
        }
    }
    return image;
}
