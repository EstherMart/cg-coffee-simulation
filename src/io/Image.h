#pragma once
#include <optional>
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
    // Cor do pixel; linha 0 e o topo da imagem.
    const Color& at(int column, int row) const { return pixels_[row * width_ + column]; }

    // Grava em formato PPM (P6). Retorna false se nao conseguir abrir o arquivo.
    bool writePpm(const std::string& path) const;

    // Grava em formato PNG (RGB, 8 bits), sem biblioteca externa: o zlib vai em
    // blocos "stored" (sem compressao), entao o arquivo tem o tamanho do PPM, mas
    // abre em qualquer visualizador. Retorna false se nao conseguir gravar.
    bool writePng(const std::string& path) const;

    // Le uma imagem PNG ou PPM, escolhendo pelo conteudo do arquivo (nao pela extensao).
    // Retorna std::nullopt se o arquivo nao existir ou nao for um PNG/PPM valido.
    static std::optional<Image> read(const std::string& path);

    // Le um PNG sem biblioteca externa: todos os tipos de cor (cinza, RGB, paleta,
    // com ou sem alfa; o alfa e ignorado), profundidades de 1 a 16 bits e os cinco
    // filtros. Nao le PNG entrelacado (Adam7). Confere o CRC de cada bloco.
    static std::optional<Image> readPng(const std::string& path);

    // Le um PPM binario (P6, 8 bits por canal; aceita comentarios "#" no cabecalho).
    // Retorna std::nullopt se o arquivo nao existir ou nao for um P6 valido.
    static std::optional<Image> readPpm(const std::string& path);

private:
    int width_;
    int height_;
    std::vector<Color> pixels_;
};
