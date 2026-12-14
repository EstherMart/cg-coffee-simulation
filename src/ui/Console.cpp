#include "ui/Console.h"

#include <chrono>
#include <cstdio>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <vector>

#include "render/Renderer.h"
#include "scene/Views.h"
#include "transform/Transform.h"
#include "ui/Pick.h"

namespace {

std::string format(const Vec3& v) {
    char text[96];
    std::snprintf(text, sizeof(text), "(%.3f, %.3f, %.3f)", v.x, v.y, v.z);
    return text;
}

Vec3 centerOf(const AABB& box) { return (box.min + box.max) * 0.5; }

// Le tres numeros seguidos; false se faltar algum.
bool readVec3(std::istringstream& args, Vec3& v) { return static_cast<bool>(args >> v.x >> v.y >> v.z); }

// Alvo de uma transformacao: um objeto ou um grupo de pecas com o mesmo prefixo
// (ex.: "stool_1" = stool_1_leg + stool_1_seat). `box` envolve todas as pecas.
struct Target {
    std::string label;
    std::vector<std::string> names;
    AABB box;
};

// Nome exato primeiro; senao, todas as pecas "nome_*". std::nullopt se nada casar.
std::optional<Target> resolve(const Session& session, const std::string& name) {
    Target target{name, {}, {}};
    if (const SceneObject* object = session.scene.find(name)) {
        target.names.push_back(name);
        target.box = object->box;
        return target;
    }
    const std::string prefix = name + "_";
    session.scene.forEachObject([&](const SceneObject& object) {
        if (object.name.compare(0, prefix.size(), prefix) != 0) return;
        if (target.names.empty()) target.box = object.box;
        target.box.expand(object.box.min);
        target.box.expand(object.box.max);
        target.names.push_back(object.name);
    });
    if (target.names.empty()) return std::nullopt;
    return target;
}

Vec3 baseCenterOf(const AABB& box) { return {centerOf(box).x, box.min.y, centerOf(box).z}; }

// Aplica `m` em todas as pecas do alvo (ou em nenhuma, se alguma recusar) e traduz o resultado.
CommandResult applyTransform(Session& session, const Target& target, const Mat4& m,
                             const std::string& what) {
    for (const std::string& name : target.names) {
        if (!session.scene.find(name)->shape->canTransform(m)) {
            return {"\"" + name + "\" nao aceita " + what +
                    ": esfera, cilindro e cone so aceitam translacao, rotacao, espelho e escala"
                    " uniforme (use uma malha)"};
        }
    }
    for (const std::string& name : target.names) session.scene.transformObject(name, m);

    // Caixa do alvo depois da transformacao.
    AABB box = session.scene.find(target.names.front())->box;
    for (const std::string& name : target.names) {
        box.expand(session.scene.find(name)->box.min);
        box.expand(session.scene.find(name)->box.max);
    }
    std::string message = "ok: " + what + " em \"" + target.label + "\" (" +
                          std::to_string(target.names.size()) + " peca(s)); caixa agora " +
                          format(box.min) + " a " + format(box.max);
    if (box.min.x <= 0 || box.min.y <= 0 || box.min.z <= 0) {
        message += "\n  atencao: o objeto saiu do primeiro octante";
    }
    return {message, true};
}

// Matriz `m` aplicada em torno de `pivot`: leva o pivo a origem, aplica e volta.
Mat4 around(const Vec3& pivot, const Mat4& m) { return translate(pivot) * m * translate(-pivot); }

CommandResult notFound(const std::string& name) {
    return {"objeto \"" + name + "\" nao existe (use: list)"};
}

CommandResult cmdTranslate(Session& session, std::istringstream& args) {
    std::string name;
    Vec3 offset;
    if (!(args >> name) || !readVec3(args, offset)) return {"uso: translate <objeto> dx dy dz"};
    const auto target = resolve(session, name);
    if (!target) return notFound(name);
    return applyTransform(session, *target, translate(offset), "translacao");
}

CommandResult cmdRotate(Session& session, std::istringstream& args) {
    std::string name, axis;
    if (!(args >> name >> axis)) return {"uso: rotate <objeto> x|y|z graus  ou  rotate <objeto> axis ax ay az graus"};
    const auto target = resolve(session, name);
    if (!target) return notFound(name);
    const Vec3 pivot = centerOf(target->box);  // gira em torno do proprio centro

    double degrees = 0;
    if (axis == "axis") {
        Vec3 direction;
        if (!readVec3(args, direction) || !(args >> degrees)) return {"uso: rotate <objeto> axis ax ay az graus"};
        if (length(direction) == 0) return {"o eixo nao pode ser nulo"};
        // Eixo arbitrario por quaternio, passando pelo centro do objeto.
        return applyTransform(session, *target, rotateAround(direction, degrees, pivot),
                              "rotacao (quaternio) em torno de " + format(direction));
    }
    if (!(args >> degrees)) return {"uso: rotate <objeto> x|y|z graus"};
    if (axis == "x") return applyTransform(session, *target, around(pivot, rotateX(degrees)), "rotacao em x");
    if (axis == "y") return applyTransform(session, *target, around(pivot, rotateY(degrees)), "rotacao em y");
    if (axis == "z") return applyTransform(session, *target, around(pivot, rotateZ(degrees)), "rotacao em z");
    return {"eixo invalido: use x, y, z ou axis"};
}

CommandResult cmdScale(Session& session, std::istringstream& args) {
    std::string name;
    double sx = 0, sy = 0, sz = 0;
    if (!(args >> name >> sx)) return {"uso: scale <objeto> s  ou  scale <objeto> sx sy sz"};
    if (!(args >> sy >> sz)) sy = sz = sx;  // um numero so: escala uniforme
    if (sx <= 0 || sy <= 0 || sz <= 0) return {"os fatores de escala devem ser positivos"};
    const auto target = resolve(session, name);
    if (!target) return notFound(name);
    // Em torno do centro da base, para o objeto continuar apoiado onde estava.
    return applyTransform(session, *target, around(baseCenterOf(target->box), scale(sx, sy, sz)),
                          "escala");
}

CommandResult cmdShear(Session& session, std::istringstream& args) {
    static const std::map<std::string, Mat4 (*)(double)> kShears = {
        {"xy", shearXY}, {"xz", shearXZ}, {"yx", shearYX},
        {"yz", shearYZ}, {"zx", shearZX}, {"zy", shearZY}};
    std::string name, plane;
    double k = 0;
    if (!(args >> name >> plane >> k)) return {"uso: shear <objeto> xy|xz|yx|yz|zx|zy k"};
    const auto shear = kShears.find(plane);
    if (shear == kShears.end()) return {"par de eixos invalido: use xy, xz, yx, yz, zx ou zy"};
    const auto target = resolve(session, name);
    if (!target) return notFound(name);
    // Em torno da base: o pe do objeto fica parado e o topo inclina.
    return applyTransform(session, *target, around(baseCenterOf(target->box), shear->second(k)),
                          "cisalhamento " + plane);
}

CommandResult cmdMirror(Session& session, std::istringstream& args) {
    std::string name;
    Vec3 point, normal;
    if (!(args >> name) || !readVec3(args, point) || !readVec3(args, normal)) {
        return {"uso: mirror <objeto> px py pz nx ny nz   (ponto e normal do plano)"};
    }
    if (length(normal) == 0) return {"a normal do plano nao pode ser nula"};
    const auto target = resolve(session, name);
    if (!target) return notFound(name);
    return applyTransform(session, *target, mirror(point, normal), "espelho");
}

CommandResult cmdPick(Session& session, std::istringstream& args) {
    int column = 0, row = 0;
    if (!(args >> column >> row)) return {"uso: pick coluna linha   (0,0 = canto superior esquerdo)"};
    const auto result = pick(session.scene, session.camera, column, row, session.width, session.height);
    if (!result) return {"pixel (" + std::to_string(column) + ", " + std::to_string(row) + "): fundo"};
    char distance[32];
    std::snprintf(distance, sizeof(distance), "%.3f", result->distance);
    return {"pixel (" + std::to_string(column) + ", " + std::to_string(row) + "): \"" +
            result->name + "\" em " + format(result->point) + ", distancia " + distance};
}

std::string describeCamera(const Camera& c) {
    static const char* const kNames[] = {"perspectiva", "ortografica", "obliqua"};
    char window[128];
    std::snprintf(window, sizeof(window), "d=%.3f janela x[%.3f, %.3f] y[%.3f, %.3f]",
                  c.focalDistance, c.xmin, c.xmax, c.ymin, c.ymax);
    return "eye " + format(c.eye) + " at " + format(c.at) + " up " + format(c.up) + "\n  " +
           window + " projecao " + kNames[static_cast<int>(c.projection)];
}

CommandResult cmdCamera(Session& session, std::istringstream& args) {
    std::string field;
    Camera& camera = session.camera;
    if (!(args >> field)) return {describeCamera(camera)};
    bool ok = false;
    if (field == "eye") ok = readVec3(args, camera.eye);
    else if (field == "at") ok = readVec3(args, camera.at);
    else if (field == "up") ok = readVec3(args, camera.up);
    else if (field == "d") ok = static_cast<bool>(args >> camera.focalDistance) && camera.focalDistance > 0;
    else if (field == "window") ok = static_cast<bool>(args >> camera.xmin >> camera.xmax >> camera.ymin >> camera.ymax);
    if (!ok) return {"uso: camera [eye|at|up x y z | d valor | window xmin xmax ymin ymax]"};
    return {describeCamera(camera), true};
}

CommandResult cmdZoom(Session& session, std::istringstream& args) {
    double factor = 0;
    if (!(args >> factor) || factor <= 0) return {"uso: zoom fator   (< 1 aproxima, > 1 afasta)"};
    session.camera.zoom(factor);
    return {std::string(factor < 1 ? "zoom in" : "zoom out") + ": " + describeCamera(session.camera), true};
}

CommandResult cmdProjection(Session& session, std::istringstream& args) {
    std::string kind;
    args >> kind;
    Camera& camera = session.camera;
    if (kind == "perspective" || kind == "perspectiva") camera.projection = Projection::Perspective;
    else if (kind == "ortho" || kind == "orto") camera.projection = Projection::Orthographic;
    else if (kind == "oblique" || kind == "obliqua") {
        camera.projection = Projection::Oblique;
        double angle = 0, factor = 0;
        if (args >> angle >> factor) camera.obliqueAngleDegrees = angle, camera.obliqueFactor = factor;
    } else {
        return {"uso: projection perspective | ortho | oblique [angulo fator]\n"
                "  (nas paralelas a janela e em metros: ex. camera window -2 2 -2 2)"};
    }
    return {describeCamera(camera), true};
}

CommandResult cmdView(Session& session, std::istringstream& args) {
    std::string name;
    std::string list;
    for (const NamedView& view : coffeeShopViews()) list += "\n  " + view.name + ": " + view.description;
    if (!(args >> name)) return {"vistas:" + list};
    const auto camera = findView(name);
    if (!camera) return {"vista \"" + name + "\" nao existe; vistas:" + list};
    session.camera = *camera;
    return {"vista " + name + ": " + describeCamera(session.camera), true};
}

CommandResult cmdList(const Session& session) {
    std::string text;
    int count = 0;
    session.scene.forEachObject([&](const SceneObject& object) {
        text += (count++ % 4 == 0 ? "\n  " : "  ") + object.name;
    });
    return {std::to_string(count) + " objetos:" + text};
}

CommandResult cmdInfo(const Session& session, std::istringstream& args) {
    std::string name;
    if (!(args >> name)) return {"uso: info <objeto>"};
    const SceneObject* object = session.scene.find(name);
    if (!object) return notFound(name);
    return {"\"" + name + "\": caixa " + format(object->box.min) + " a " + format(object->box.max) +
            ", centro " + format(centerOf(object->box))};
}

}  // namespace

std::string helpText() {
    return "Comandos (rotacao, escala e cisalhamento sao em torno do proprio objeto):\n"
           "  list                               nomes dos objetos\n"
           "  info <obj>                         caixa envolvente do objeto\n"
           "  translate <obj> dx dy dz           translacao\n"
           "  rotate <obj> x|y|z graus           rotacao em um eixo\n"
           "  rotate <obj> axis ax ay az graus   rotacao em eixo arbitrario, quaternio\n"
           "  scale <obj> s | sx sy sz           escala\n"
           "  shear <obj> xy|xz|yx|yz|zx|zy k    cisalhamento, so malhas\n"
           "  mirror <obj> px py pz nx ny nz     espelho no plano ponto+normal\n"
           "  pick coluna linha                  objeto no pixel\n"
           "  camera [eye|at|up x y z | d v | window xmin xmax ymin ymax]  \n"
           "  zoom fator                         < 1 zoom in, > 1 zoom out\n"
           "  projection perspective|ortho|oblique [angulo fator]  \n"
           "  view [nome]                        vistas prontas (fuga1, fuga2, fuga3, ...)\n"
           "  render [arquivo.png]               grava a imagem de novo\n"
           "  help | quit";
}

CommandResult execute(Session& session, const std::string& line) {
    std::istringstream args(line);
    std::string command;
    if (!(args >> command) || command[0] == '#') return {};

    if (command == "translate") return cmdTranslate(session, args);
    if (command == "rotate") return cmdRotate(session, args);
    if (command == "scale") return cmdScale(session, args);
    if (command == "shear") return cmdShear(session, args);
    if (command == "mirror") return cmdMirror(session, args);
    if (command == "pick") return cmdPick(session, args);
    if (command == "camera") return cmdCamera(session, args);
    if (command == "zoom") return cmdZoom(session, args);
    if (command == "projection") return cmdProjection(session, args);
    if (command == "view") return cmdView(session, args);
    if (command == "list") return cmdList(session);
    if (command == "info") return cmdInfo(session, args);
    if (command == "render") {
        std::string path;
        if (args >> path) session.outputPath = path;
        return {"", true};
    }
    if (command == "help") return {helpText()};
    if (command == "quit" || command == "exit") return {"ate mais", false, true};
    return {"comando desconhecido: " + command + " (digite help)"};
}

std::string renderSession(const Session& session) {
    const auto start = std::chrono::steady_clock::now();
    const Image image = render(session.scene, session.camera, session.width, session.height);
    const double seconds =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    if (!image.writePng(session.outputPath)) return "erro: nao foi possivel gravar " + session.outputPath;
    char text[64];
    std::snprintf(text, sizeof(text), " (%.2f s)", seconds);
    return "imagem gravada em " + session.outputPath + text;
}

void runConsole(Session& session, std::istream& in, std::ostream& out) {
    out << "Terminal da cafeteria. Digite help para ver os comandos.\n"
        << renderSession(session) << "\n> " << std::flush;
    std::string line;
    while (std::getline(in, line)) {
        const CommandResult result = execute(session, line);
        if (!result.message.empty()) out << result.message << "\n";
        if (result.quit) return;
        if (result.rerender) out << renderSession(session) << "\n";
        out << "> " << std::flush;
    }
    out << "\n";
}
