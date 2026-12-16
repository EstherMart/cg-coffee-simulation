#pragma once
#include <iosfwd>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "camera/Camera.h"
#include "scene/Scene.h"

// Cena guardada antes de um comando, para o `undo`.
struct SceneSnapshot {
    Scene scene;
    std::map<std::string, Color> lightsOff;
};

// Estado de uma sessao interativa: cena, camera e onde gravar a imagem.
struct Session {
    Scene scene;
    Camera camera;
    int width = 500;
    int height = 500;
    std::string outputPath = "output/interativo.png";
    std::optional<Vec3> lastPick = std::nullopt;  // ponto do ultimo pick, para `pivot pick`
    std::map<std::string, Color> lightsOff = {};  // luzes apagadas e a intensidade que tinham
    std::vector<SceneSnapshot> undoStack = {};    // mais recente no fim
};

// Resposta a um comando: texto para o usuario e o que fazer em seguida.
struct CommandResult {
    std::string message;
    bool rerender = false;  // a cena ou a camera mudou: gerar a imagem de novo
    bool quit = false;
};

// Interpreta uma linha de comando ("translate mesa 0.5 0 0", "pick 250 300"...).
// Linhas vazias e comentarios (#) sao ignorados. Nunca lanca excecao por entrada invalida.
CommandResult execute(Session& session, const std::string& line);

// Lista de comandos aceitos.
std::string helpText();

// Renderiza a sessao e grava em session.outputPath; devolve a mensagem para o usuario.
std::string renderSession(const Session& session);

// Laco do terminal: le comandos de `in` ate "quit" ou fim da entrada, re-renderizando
// sempre que algo mudar. Funciona tambem com um roteiro: `coffee --interactive < roteiro.txt`.
void runConsole(Session& session, std::istream& in, std::ostream& out);
