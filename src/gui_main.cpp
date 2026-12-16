// Interface grafica: janela GLUT que so EXIBE a imagem do nosso ray casting.
// O OpenGL nao calcula nada da cena: recebe os pixels prontos (glDrawPixels).
// Mouse faz o pick; teclado troca vista, zoom, projecao e move o objeto
// selecionado; o terminal continua aceitando os mesmos comandos do modo --interactive.
#define GL_SILENCE_DEPRECATION
#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#ifndef _WIN32
#include <sys/select.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "render/Renderer.h"
#include "scene/CoffeeShop.h"
#include "scene/Views.h"
#include "ui/Console.h"
#include "ui/Pick.h"

namespace {
constexpr int kDefaultSize = 500;  // aumente arrastando a borda ou com `coffee_gui 900`
const char* const kKeys =
    "Janela: clique = pick | 1-8 = vistas | +/- = zoom | p/o/b = perspectiva/orto/obliqua\n"
    "        setas = move o selecionado em x/z | PgUp/PgDn = em y | r/R = gira o selecionado em y\n"
    "        arraste a borda da janela para aumentar (a cena e renderizada de novo no tamanho novo).\n"
    "        Esc = sair. No terminal, os comandos de 'help' tambem funcionam.\n";

Session* gSession = nullptr;
std::vector<unsigned char> gPixels;  // RGB, linha 0 embaixo (convencao do OpenGL)
std::string gSelected;               // objeto escolhido pelo pick

// Renderiza a cena (a mao) e copia para o buffer da janela, destacando o selecionado.
void refresh() {
    const Session& s = *gSession;
    const Image image = render(s.scene, s.camera, s.width, s.height);
    gPixels.assign(s.width * s.height * 3, 0);
    for (int row = 0; row < s.height; ++row) {
        for (int column = 0; column < s.width; ++column) {
            Color c = image.at(column, row);
            if (!gSelected.empty()) {
                const auto hit = pick(s.scene, s.camera, column, row, s.width, s.height);
                if (hit && hit->name == gSelected) c = c * 0.6 + Color(1.0, 0.85, 0.2) * 0.4;
            }
            unsigned char* p = &gPixels[((s.height - 1 - row) * s.width + column) * 3];
            for (int i = 0; i < 3; ++i) {
                const double v = i == 0 ? c.x : (i == 1 ? c.y : c.z);
                p[i] = static_cast<unsigned char>(std::min(1.0, std::max(0.0, v)) * 255.0 + 0.5);
            }
        }
    }
    glutPostRedisplay();
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    glRasterPos2i(-1, -1);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);  // linhas RGB sem preenchimento, em qualquer largura
    glDrawPixels(gSession->width, gSession->height, GL_RGB, GL_UNSIGNED_BYTE, gPixels.data());
    glutSwapBuffers();
}

// Janela redimensionada: renderiza de novo no tamanho novo, sempre quadrado (a janela
// da camera e quadrada; um retangulo esticaria a imagem). O pick usa o mesmo tamanho.
void reshape(int width, int height) {
    const int size = std::max(width, height);
    if (width != height) {
        glutReshapeWindow(size, size);  // chama reshape de novo, ja quadrada
        return;
    }
    if (size == gSession->width) return;
    gSession->width = gSession->height = size;
    glViewport(0, 0, size, size);
    std::cout << "janela " << size << "x" << size << "\n> " << std::flush;
    refresh();
}

// Executa um comando do terminal e re-renderiza se algo mudou.
void run(const std::string& command) {
    const CommandResult result = execute(*gSession, command);
    if (!result.message.empty()) std::cout << result.message << "\n";
    if (result.quit) std::exit(0);
    if (result.rerender) refresh();
}

void mouse(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) return;
    const auto hit = pick(gSession->scene, gSession->camera, x, y, gSession->width, gSession->height);
    gSelected = hit ? hit->name : "";
    // Mesmo comando do terminal: mostra nome e ponto 3D, e guarda o ponto para `pivot pick`.
    std::cout << "pick: "
              << execute(*gSession, "pick " + std::to_string(x) + " " + std::to_string(y)).message
              << "\n> " << std::flush;
    glutSetWindowTitle(hit ? ("Cafeteria - " + hit->name).c_str() : "Cafeteria");
    refresh();
}

void keyboard(unsigned char key, int, int) {
    static const char* const kViews[] = {"final", "zoom_in", "zoom_out", "fuga1",
                                         "fuga2", "fuga3",   "orto",     "obliqua"};
    if (key == 27) std::exit(0);
    if (key >= '1' && key <= '8') run(std::string("view ") + kViews[key - '1']);
    else if (key == '+' || key == '=') run("zoom 0.8");
    else if (key == '-') run("zoom 1.25");
    else if (key == 'p') run("projection perspective");
    else if (key == 'o') run("projection ortho");
    else if (key == 'b') run("projection oblique");
    else if ((key == 'r' || key == 'R') && !gSelected.empty())
        run("rotate " + gSelected + " y " + (key == 'r' ? "15" : "-15"));
}

void special(int key, int, int) {
    if (gSelected.empty()) return;
    const char* offset = nullptr;
    if (key == GLUT_KEY_LEFT) offset = " -0.1 0 0";
    else if (key == GLUT_KEY_RIGHT) offset = " 0.1 0 0";
    else if (key == GLUT_KEY_UP) offset = " 0 0 -0.1";
    else if (key == GLUT_KEY_DOWN) offset = " 0 0 0.1";
    else if (key == GLUT_KEY_PAGE_UP) offset = " 0 0.1 0";
    else if (key == GLUT_KEY_PAGE_DOWN) offset = " 0 -0.1 0";
    if (offset) run("translate " + gSelected + offset);
}

#ifndef _WIN32
// Le comandos do terminal sem travar a janela (select com tempo zero). Usa read() em vez de
// std::cin para enxergar todas as linhas de uma vez quando varias sao coladas juntas.
// No Windows o console nao aceita select: la a janela funciona so com mouse e teclado.
void pollTerminal(int) {
    static std::string pending;
    fd_set input;
    FD_ZERO(&input);
    FD_SET(STDIN_FILENO, &input);
    timeval noWait{0, 0};
    if (select(STDIN_FILENO + 1, &input, nullptr, nullptr, &noWait) > 0) {
        char buffer[4096];
        const ssize_t count = read(STDIN_FILENO, buffer, sizeof(buffer));
        if (count <= 0) std::exit(0);
        pending.append(buffer, static_cast<std::size_t>(count));
        for (std::size_t end = pending.find('\n'); end != std::string::npos; end = pending.find('\n')) {
            const std::string line = pending.substr(0, end);
            pending.erase(0, end + 1);
            run(line);
        }
        std::cout << "> " << std::flush;
    }
    glutTimerFunc(50, pollTerminal, 0);
}
#endif
}  // namespace

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    // Tamanho inicial opcional: `coffee_gui 900` abre uma janela 900x900.
    const int size = argc > 1 && std::atoi(argv[1]) > 0 ? std::atoi(argv[1]) : kDefaultSize;
    Session session{buildCoffeeShop(), *findView("final"), size, size, "output/interativo.png"};
    gSession = &session;

    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(size, size);
    glutCreateWindow("Cafeteria");
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
#ifndef _WIN32
    glutTimerFunc(50, pollTerminal, 0);
#endif

    std::cout << kKeys << helpText() << "\n> " << std::flush;
    refresh();
    glutMainLoop();
    return 0;
}
