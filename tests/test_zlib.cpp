#include <cstdint>
#include <vector>

#include "Check.h"
#include "PngSamples.h"
#include "io/Zlib.h"

namespace {
std::vector<unsigned char> pattern(std::size_t n) {
    std::vector<unsigned char> data(n);
    for (std::size_t i = 0; i < n; ++i) data[i] = static_cast<unsigned char>((i % 23) + ((i / 40) % 4));
    return data;
}

void adlerMatchesKnownValues() {
    const unsigned char wiki[] = {'W', 'i', 'k', 'i', 'p', 'e', 'd', 'i', 'a'};
    CHECK(adler32(wiki, sizeof(wiki)) == 0x11E60398u);  // exemplo classico da Wikipedia
    CHECK(adler32(nullptr, 0) == 1u);
}

template <std::size_t N>
std::optional<std::vector<unsigned char>> inflate(const unsigned char (&stream)[N],
                                                  std::size_t maxOutput = 1 << 20) {
    return zlibDecompress(stream, N, maxOutput);
}

void allThreeBlockTypesDecode() {
    const std::vector<unsigned char> expected = pattern(png_samples::kZlibPatternSize);
    const auto stored = inflate(png_samples::zlib_stored);
    const auto fixed = inflate(png_samples::zlib_fixo);
    const auto dynamic = inflate(png_samples::zlib_dinamico);
    CHECK(stored.has_value() && *stored == expected);
    CHECK(fixed.has_value() && *fixed == expected);
    CHECK(dynamic.has_value() && *dynamic == expected);
}

// Repeticoes enormes: copias de tamanho 258 (maior possivel) e distancia ~25000
// (ultima faixa de distancias do deflate). Mesma formula de long_run_pattern().
void longRunsAndFarDistancesDecode() {
    std::vector<unsigned char> expected;
    for (int i = 0; i < 300; ++i) expected.push_back(static_cast<unsigned char>((i * 37 + (i * i) % 101) % 256));
    expected.insert(expected.end(), 24700, 0);
    for (int i = 0; i < 300; ++i) expected.push_back(static_cast<unsigned char>((i * 37 + (i * i) % 101) % 256));

    const auto decoded = inflate(png_samples::zlib_repeticao_longa, 1 << 20);
    CHECK(decoded.has_value());
    CHECK(decoded->size() == expected.size());
    CHECK(*decoded == expected);
}

void outputLimitIsEnforced() {
    const std::size_t size = png_samples::kZlibPatternSize;
    CHECK(inflate(png_samples::zlib_dinamico, size).has_value());      // cabe exatamente
    CHECK(!inflate(png_samples::zlib_dinamico, size - 1).has_value());  // passou do limite
    CHECK(!inflate(png_samples::zlib_fixo, size - 1).has_value());
    CHECK(!inflate(png_samples::zlib_stored, size - 1).has_value());
}

void corruptedStreamsAreRejected() {
    std::vector<unsigned char> stream(png_samples::zlib_dinamico,
                                      png_samples::zlib_dinamico + sizeof(png_samples::zlib_dinamico));
    auto decode = [&](const std::vector<unsigned char>& s) {
        return zlibDecompress(s.data(), s.size(), 1 << 20);
    };
    CHECK(decode(stream).has_value());

    std::vector<unsigned char> badAdler = stream;
    badAdler.back() ^= 0x01;  // soma de verificacao errada
    CHECK(!decode(badAdler).has_value());

    std::vector<unsigned char> truncated(stream.begin(), stream.end() - 10);
    CHECK(!decode(truncated).has_value());

    std::vector<unsigned char> badMethod = stream;
    badMethod[0] = 0x79;  // metodo 9 nao existe
    CHECK(!decode(badMethod).has_value());

    std::vector<unsigned char> badCheck = stream;
    badCheck[1] ^= 0x01;  // cabecalho deixa de ser multiplo de 31
    CHECK(!decode(badCheck).has_value());

    CHECK(!zlibDecompress(stream.data(), 0, 1 << 20).has_value());
    CHECK(!zlibDecompress(stream.data(), 3, 1 << 20).has_value());
}

void invalidBlocksAreRejected() {
    // Tipo de bloco 3 (reservado): BFINAL = 1, BTYPE = 11.
    const std::vector<unsigned char> reserved = {0x78, 0x01, 0x07, 0, 0, 0, 0, 0};
    CHECK(!zlibDecompress(reserved.data(), reserved.size(), 100).has_value());
    // Bloco stored com NLEN que nao e o complemento de LEN.
    const std::vector<unsigned char> badLength = {0x78, 0x01, 0x01, 0x02, 0x00, 0x00, 0x00, 'a', 'b', 0, 0, 0, 0};
    CHECK(!zlibDecompress(badLength.data(), badLength.size(), 100).has_value());
    // Stored valido de 2 bytes "ab" (Adler-32 de "ab" = 0x012600C4).
    const std::vector<unsigned char> ok = {0x78, 0x01, 0x01, 0x02, 0x00, 0xFD, 0xFF, 'a', 'b', 0x01, 0x26, 0x00, 0xC4};
    const auto decoded = zlibDecompress(ok.data(), ok.size(), 100);
    CHECK(decoded.has_value() && decoded->size() == 2 && (*decoded)[0] == 'a' && (*decoded)[1] == 'b');
}
}  // namespace

int main() {
    adlerMatchesKnownValues();
    allThreeBlockTypesDecode();
    longRunsAndFarDistancesDecode();
    outputLimitIsEnforced();
    corruptedStreamsAreRejected();
    invalidBlocksAreRejected();
    return 0;
}
