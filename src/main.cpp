#include <iostream>
#include <string>

#include "render/Renderer.h"
#include "scene/CoffeeShop.h"
#include "scene/Views.h"
#include "ui/Console.h"

namespace {
const char* const kUsage =
    "uso: coffee [--view nome] [--out arquivo.png|.ppm] [--size pixels] [--interactive]\n"
    "  --view nome      camera pronta (padrao: final); --list-views mostra todas\n"
    "  --out arquivo    onde gravar a imagem (padrao: output/coffee.png)\n"
    "  --size pixels    largura e altura da imagem (padrao: 500)\n"
    "  --interactive    terminal para transformar objetos, mover a camera e fazer pick\n";

struct Options {
    std::string view = "final";
    std::string out = "output/coffee.png";
    int size = 500;
    bool interactive = false;
    bool listViews = false;
};

bool endsWith(const std::string& text, const std::string& suffix) {
    return text.size() >= suffix.size() &&
           text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// Le os argumentos; false (com mensagem) se algum for invalido.
bool parseOptions(int argc, char** argv, Options& options) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const bool hasValue = i + 1 < argc;
        if (arg == "--view" && hasValue) options.view = argv[++i];
        else if (arg == "--out" && hasValue) options.out = argv[++i];
        else if (arg == "--size" && hasValue) options.size = std::atoi(argv[++i]);
        else if (arg == "--interactive") options.interactive = true;
        else if (arg == "--list-views") options.listViews = true;
        else {
            std::cerr << "argumento invalido: " << arg << "\n" << kUsage;
            return false;
        }
    }
    if (options.size <= 0) {
        std::cerr << "--size deve ser positivo\n";
        return false;
    }
    return true;
}
}  // namespace

int main(int argc, char** argv) {
    Options options;
    if (!parseOptions(argc, argv, options)) return 1;

    if (options.listViews) {
        for (const NamedView& view : coffeeShopViews()) {
            std::cout << view.name << ": " << view.description << "\n";
        }
        return 0;
    }

    const auto camera = findView(options.view);
    if (!camera) {
        std::cerr << "vista desconhecida: " << options.view << " (use --list-views)\n";
        return 1;
    }

    Session session{buildCoffeeShop(), *camera, options.size, options.size, options.out};
    if (options.interactive) {
        if (options.out == Options{}.out) session.outputPath = "output/interativo.png";
        runConsole(session, std::cin, std::cout);
        return 0;
    }

    // Modo direto: uma imagem e sai. PPM se o nome terminar em .ppm, senao PNG.
    const Image image = render(session.scene, session.camera, session.width, session.height);
    const bool ok = endsWith(options.out, ".ppm") ? image.writePpm(options.out)
                                                  : image.writePng(options.out);
    if (!ok) {
        std::cerr << "Erro: nao foi possivel gravar " << options.out << "\n";
        return 1;
    }
    std::cout << "Imagem gravada em " << options.out << "\n";
    return 0;
}
