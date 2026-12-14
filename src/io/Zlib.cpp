#include "io/Zlib.h"

#include <algorithm>
#include <array>
#include <utility>

namespace {
constexpr int kMaxBits = 15;

// Le bits de um fluxo deflate: o primeiro bit e o menos significativo do byte.
class BitReader {
public:
    BitReader(const unsigned char* data, std::size_t size) : data_(data), size_(size) {}

    bool bit(unsigned& value) {
        if (pos_ >= size_) return false;
        value = (data_[pos_] >> bitPos_) & 1u;
        if (++bitPos_ == 8) {
            bitPos_ = 0;
            ++pos_;
        }
        return true;
    }

    bool bits(int count, unsigned& value) {
        value = 0;
        for (int i = 0; i < count; ++i) {
            unsigned b = 0;
            if (!bit(b)) return false;
            value |= b << i;
        }
        return true;
    }

    void alignToByte() {
        if (bitPos_ != 0) {
            bitPos_ = 0;
            ++pos_;
        }
    }

    // Pega `count` bytes inteiros (precisa estar alinhado).
    bool bytes(std::size_t count, const unsigned char*& out) {
        if (size_ - pos_ < count) return false;
        out = data_ + pos_;
        pos_ += count;
        return true;
    }

private:
    const unsigned char* data_;
    std::size_t size_;
    std::size_t pos_ = 0;
    int bitPos_ = 0;
};

// Codigo de Huffman canonico: quantos codigos existem em cada comprimento e os
// simbolos ordenados (mesma ideia do "puff.c" do zlib).
struct Huffman {
    std::array<unsigned short, kMaxBits + 1> count{};
    std::array<unsigned short, 288> symbol{};
};

bool buildHuffman(Huffman& h, const unsigned char* lengths, int n) {
    h.count.fill(0);
    for (int s = 0; s < n; ++s) ++h.count[lengths[s]];
    if (h.count[0] == n) return true;  // nenhum codigo

    int left = 1;  // rejeita codigos com mais entradas do que cabem
    for (int len = 1; len <= kMaxBits; ++len) {
        left <<= 1;
        left -= h.count[len];
        if (left < 0) return false;
    }

    std::array<unsigned short, kMaxBits + 2> offsets{};
    for (int len = 1; len < kMaxBits; ++len) offsets[len + 1] = offsets[len] + h.count[len];
    for (int s = 0; s < n; ++s) {
        if (lengths[s] != 0) h.symbol[offsets[lengths[s]]++] = static_cast<unsigned short>(s);
    }
    return true;
}

// Decodifica um simbolo; -1 se os dados acabarem ou o codigo for invalido.
int decodeSymbol(BitReader& in, const Huffman& h) {
    int code = 0, first = 0, index = 0;
    for (int len = 1; len <= kMaxBits; ++len) {
        unsigned bit = 0;
        if (!in.bit(bit)) return -1;
        code |= static_cast<int>(bit);
        const int count = h.count[len];
        if (code - count < first) return h.symbol[index + (code - first)];
        index += count;
        first = (first + count) << 1;
        code <<= 1;
    }
    return -1;
}

constexpr unsigned short kLengthBase[29] = {3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15, 17, 19, 23, 27,
                                            31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
constexpr unsigned short kLengthExtra[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                                             2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
constexpr unsigned short kDistBase[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,
                                          33,  49,  65,  97,  129, 193,  257,  385,  513,  769,
                                          1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
constexpr unsigned short kDistExtra[30] = {0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                                           6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

// Decodifica literais e copias ("distancia, tamanho") ate o simbolo de fim de bloco.
bool inflateCodes(BitReader& in, const Huffman& literals, const Huffman& distances,
                  std::vector<unsigned char>& out, std::size_t maxOutput) {
    for (;;) {
        int symbol = decodeSymbol(in, literals);
        if (symbol < 0) return false;
        if (symbol < 256) {
            if (out.size() >= maxOutput) return false;
            out.push_back(static_cast<unsigned char>(symbol));
        } else if (symbol == 256) {
            return true;
        } else {
            symbol -= 257;
            if (symbol >= 29) return false;
            unsigned extra = 0;
            if (!in.bits(kLengthExtra[symbol], extra)) return false;
            const std::size_t length = kLengthBase[symbol] + extra;

            const int distSymbol = decodeSymbol(in, distances);
            if (distSymbol < 0 || distSymbol >= 30) return false;
            if (!in.bits(kDistExtra[distSymbol], extra)) return false;
            const std::size_t distance = kDistBase[distSymbol] + extra;

            if (distance > out.size() || length > maxOutput - out.size()) return false;
            const std::size_t from = out.size() - distance;
            for (std::size_t i = 0; i < length; ++i) {
                const unsigned char byte = out[from + i];  // a copia pode se sobrepor
                out.push_back(byte);
            }
        }
    }
}

bool inflateStored(BitReader& in, std::vector<unsigned char>& out, std::size_t maxOutput) {
    in.alignToByte();
    const unsigned char* header = nullptr;
    if (!in.bytes(4, header)) return false;
    const std::size_t length = header[0] | (header[1] << 8);
    const std::size_t complement = header[2] | (header[3] << 8);
    if (length != (~complement & 0xFFFFu)) return false;
    const unsigned char* data = nullptr;
    if (length > maxOutput - out.size() || !in.bytes(length, data)) return false;
    out.insert(out.end(), data, data + length);
    return true;
}

bool inflateFixed(BitReader& in, std::vector<unsigned char>& out, std::size_t maxOutput) {
    static const std::pair<Huffman, Huffman> tables = [] {
        unsigned char lengths[288];
        for (int i = 0; i < 144; ++i) lengths[i] = 8;
        for (int i = 144; i < 256; ++i) lengths[i] = 9;
        for (int i = 256; i < 280; ++i) lengths[i] = 7;
        for (int i = 280; i < 288; ++i) lengths[i] = 8;
        std::pair<Huffman, Huffman> t;
        buildHuffman(t.first, lengths, 288);
        unsigned char distLengths[30];
        std::fill(distLengths, distLengths + 30, static_cast<unsigned char>(5));
        buildHuffman(t.second, distLengths, 30);
        return t;
    }();
    return inflateCodes(in, tables.first, tables.second, out, maxOutput);
}

bool inflateDynamic(BitReader& in, std::vector<unsigned char>& out, std::size_t maxOutput) {
    unsigned literalCount = 0, distanceCount = 0, codeLengthCount = 0;
    if (!in.bits(5, literalCount) || !in.bits(5, distanceCount) || !in.bits(4, codeLengthCount)) {
        return false;
    }
    literalCount += 257;
    distanceCount += 1;
    codeLengthCount += 4;
    if (literalCount > 286 || distanceCount > 30) return false;

    // Primeiro vem o codigo que descreve os comprimentos dos outros dois.
    static const unsigned char order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    unsigned char lengths[286 + 30] = {};
    for (unsigned i = 0; i < codeLengthCount; ++i) {
        unsigned value = 0;
        if (!in.bits(3, value)) return false;
        lengths[order[i]] = static_cast<unsigned char>(value);
    }
    Huffman codeLengthCode;
    if (!buildHuffman(codeLengthCode, lengths, 19)) return false;

    unsigned char all[286 + 30] = {};
    const unsigned total = literalCount + distanceCount;
    unsigned index = 0;
    while (index < total) {
        const int symbol = decodeSymbol(in, codeLengthCode);
        if (symbol < 0) return false;
        if (symbol < 16) {
            all[index++] = static_cast<unsigned char>(symbol);
            continue;
        }
        unsigned char value = 0;
        unsigned repeat = 0, extra = 0;
        if (symbol == 16) {  // repete o comprimento anterior 3 a 6 vezes
            if (index == 0 || !in.bits(2, extra)) return false;
            value = all[index - 1];
            repeat = 3 + extra;
        } else if (symbol == 17) {  // 3 a 10 zeros
            if (!in.bits(3, extra)) return false;
            repeat = 3 + extra;
        } else {  // 18: 11 a 138 zeros
            if (!in.bits(7, extra)) return false;
            repeat = 11 + extra;
        }
        if (repeat > total - index) return false;
        while (repeat-- > 0) all[index++] = value;
    }
    if (all[256] == 0) return false;  // precisa existir o simbolo de fim de bloco

    Huffman literals, distances;
    if (!buildHuffman(literals, all, static_cast<int>(literalCount)) ||
        !buildHuffman(distances, all + literalCount, static_cast<int>(distanceCount))) {
        return false;
    }
    return inflateCodes(in, literals, distances, out, maxOutput);
}
}  // namespace

std::uint32_t adler32(const unsigned char* data, std::size_t size) {
    std::uint32_t a = 1, b = 0;
    for (std::size_t i = 0; i < size; ++i) {
        a = (a + data[i]) % 65521;
        b = (b + a) % 65521;
    }
    return (b << 16) | a;
}

std::optional<std::vector<unsigned char>> zlibDecompress(const unsigned char* data,
                                                         std::size_t size,
                                                         std::size_t maxOutput) {
    // Cabecalho de 2 bytes: metodo 8 (deflate), janela valida, multiplo de 31, sem dicionario.
    if (size < 2 + 4) return std::nullopt;
    if ((data[0] & 0x0F) != 8 || (data[0] >> 4) > 7) return std::nullopt;
    if (((data[0] << 8) | data[1]) % 31 != 0 || (data[1] & 0x20) != 0) return std::nullopt;

    BitReader in(data + 2, size - 2);
    std::vector<unsigned char> out;
    out.reserve(std::min<std::size_t>(maxOutput, 1u << 24));

    bool last = false;
    while (!last) {
        unsigned lastBit = 0, type = 0;
        if (!in.bit(lastBit) || !in.bits(2, type)) return std::nullopt;
        last = lastBit != 0;
        bool ok = false;
        switch (type) {
            case 0: ok = inflateStored(in, out, maxOutput); break;
            case 1: ok = inflateFixed(in, out, maxOutput); break;
            case 2: ok = inflateDynamic(in, out, maxOutput); break;
            default: ok = false;  // tipo 3 e invalido
        }
        if (!ok) return std::nullopt;
    }

    in.alignToByte();
    const unsigned char* tail = nullptr;
    if (!in.bytes(4, tail)) return std::nullopt;
    const std::uint32_t expected = (std::uint32_t(tail[0]) << 24) | (std::uint32_t(tail[1]) << 16) |
                                   (std::uint32_t(tail[2]) << 8) | tail[3];
    if (expected != adler32(out.data(), out.size())) return std::nullopt;
    return out;
}
