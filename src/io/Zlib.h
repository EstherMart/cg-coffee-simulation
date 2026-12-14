#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

// Soma de verificacao Adler-32 (final de todo fluxo zlib).
std::uint32_t adler32(const unsigned char* data, std::size_t size);

// Descomprime um fluxo zlib (RFC 1950 + deflate da RFC 1951: blocos stored, de
// Huffman fixo e de Huffman dinamico), sem biblioteca externa.
// Retorna std::nullopt se o fluxo for invalido ou truncado, se o Adler-32 nao
// bater ou se a saida passar de `maxOutput` bytes (protege contra arquivos que
// "explodem" na memoria).
std::optional<std::vector<unsigned char>> zlibDecompress(const unsigned char* data,
                                                         std::size_t size,
                                                         std::size_t maxOutput);
