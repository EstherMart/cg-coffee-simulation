#include "ui/Console.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <vector>

#include "render/Renderer.h"
#include "scene/CoffeeShop.h"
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

// Nome exato primeiro; senao, todas as pecas "nome_*". Com asterisco no fim ("moka_1*"), o
// nome exato e as pecas "nome_*" juntos. std::nullopt se nada casar.
std::optional<Target> resolve(const Session& session, const std::string& typed) {
    std::string name = typed;
    const bool whole = !name.empty() && name.back() == '*';
    if (whole) name.pop_back();
    if (name.empty()) return std::nullopt;
    Target target{name, {}, {}};
    if (const SceneObject* object = session.scene.find(name)) {
        target.names.push_back(name);
        target.box = object->box;
        if (!whole) return target;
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
    const Scene before = session.scene.clone();
    for (const std::string& name : target.names) {
        if (session.scene.transformObject(name, m) != TransformResult::Applied) {
            session.scene = before.clone();
            return {"\"" + name + "\" nao aceita " + what + ": o objeto ficaria achatado (sem volume)"};
        }
    }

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

// Retira do fim dos argumentos o pivo opcional: "pivot px py pz" ou "pivot pick" (ponto do
// ultimo pick). Sem ele, `pivot` fica vazio e vale o padrao do comando. Devolve a mensagem
// de erro, ou vazio se estiver tudo certo.
std::string takePivot(const Session& session, std::istringstream& args, std::optional<Vec3>& pivot) {
    const std::string text = args.str();
    const std::string keyword = " pivot";
    const size_t at = text.find(keyword + " ");
    if (at == std::string::npos) {
        const bool incomplete = text.size() >= keyword.size() &&
                                text.compare(text.size() - keyword.size(), keyword.size(), keyword) == 0;
        return incomplete ? "uso do pivo: ... pivot px py pz  ou  ... pivot pick" : "";
    }
    std::istringstream tail(text.substr(at + keyword.size()));
    const auto consumed = args.tellg();
    args.str(text.substr(0, at));
    args.seekg(consumed);

    std::string first;
    tail >> first;
    if (first == "pick") {
        if (!session.lastPick) return "nenhum ponto escolhido ainda: faca um pick antes de usar pivot pick";
        pivot = session.lastPick;
        return "";
    }
    std::istringstream numbers(text.substr(at + keyword.size()));
    Vec3 point;
    if (!readVec3(numbers, point)) return "uso do pivo: ... pivot px py pz  ou  ... pivot pick";
    pivot = point;
    return "";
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

// Leva o centro da base do objeto ate um ponto exato. Com dois numeros (x z) a altura
// nao muda, entao o que esta no chao continua no chao.
CommandResult cmdMoveTo(Session& session, std::istringstream& args) {
    std::string name;
    std::vector<double> values;
    double value = 0;
    args >> name;
    while (args >> value) values.push_back(value);
    if (!args.eof() || (values.size() != 2 && values.size() != 3)) {
        return {"uso: moveto <objeto> x z  (mantem a altura)  ou  moveto <objeto> x y z"
                "   (posicao do centro da base)"};
    }
    const auto target = resolve(session, name);
    if (!target) return notFound(name);
    const Vec3 from = baseCenterOf(target->box);
    const Vec3 to = values.size() == 2 ? Vec3(values[0], from.y, values[1])
                                       : Vec3(values[0], values[1], values[2]);
    return applyTransform(session, *target, translate(to - from),
                          "translacao de " + format(to - from) + " ate " + format(to));
}

CommandResult cmdRotate(Session& session, std::istringstream& args) {
    std::string name, axis;
    std::optional<Vec3> chosen;
    const std::string error = takePivot(session, args, chosen);
    if (!error.empty()) return {error};
    if (!(args >> name >> axis)) return {"uso: rotate <objeto> x|y|z graus  ou  rotate <objeto> axis ax ay az graus"};
    const auto target = resolve(session, name);
    if (!target) return notFound(name);
    // Sem pivo escolhido, gira em torno do proprio centro.
    const Vec3 pivot = chosen.value_or(centerOf(target->box));
    const std::string where = ", pivo " + format(pivot);

    double degrees = 0;
    if (axis == "axis") {
        Vec3 direction;
        if (!readVec3(args, direction) || !(args >> degrees)) return {"uso: rotate <objeto> axis ax ay az graus"};
        if (length(direction) == 0) return {"o eixo nao pode ser nulo"};
        // Eixo arbitrario por quaternio, passando pelo pivo.
        return applyTransform(session, *target, rotateAround(direction, degrees, pivot),
                              "rotacao (quaternio) em torno de " + format(direction) + where);
    }
    if (!(args >> degrees)) return {"uso: rotate <objeto> x|y|z graus"};
    if (axis == "x") return applyTransform(session, *target, around(pivot, rotateX(degrees)), "rotacao em x" + where);
    if (axis == "y") return applyTransform(session, *target, around(pivot, rotateY(degrees)), "rotacao em y" + where);
    if (axis == "z") return applyTransform(session, *target, around(pivot, rotateZ(degrees)), "rotacao em z" + where);
    return {"eixo invalido: use x, y, z ou axis"};
}

CommandResult cmdScale(Session& session, std::istringstream& args) {
    std::string name;
    double sx = 0, sy = 0, sz = 0;
    std::optional<Vec3> chosen;
    const std::string error = takePivot(session, args, chosen);
    if (!error.empty()) return {error};
    if (!(args >> name >> sx)) return {"uso: scale <objeto> s  ou  scale <objeto> sx sy sz"};
    if (!(args >> sy >> sz)) sy = sz = sx;  // um numero so: escala uniforme
    if (sx <= 0 || sy <= 0 || sz <= 0) return {"os fatores de escala devem ser positivos"};
    const auto target = resolve(session, name);
    if (!target) return notFound(name);
    // Padrao: centro da base, para o objeto continuar apoiado onde estava.
    const Vec3 pivot = chosen.value_or(baseCenterOf(target->box));
    return applyTransform(session, *target, around(pivot, scale(sx, sy, sz)),
                          "escala, pivo " + format(pivot));
}

CommandResult cmdShear(Session& session, std::istringstream& args) {
    static const std::map<std::string, Mat4 (*)(double)> kShears = {
        {"xy", shearXY}, {"xz", shearXZ}, {"yx", shearYX},
        {"yz", shearYZ}, {"zx", shearZX}, {"zy", shearZY}};
    std::string name, plane;
    double k = 0;
    std::optional<Vec3> chosen;
    const std::string error = takePivot(session, args, chosen);
    if (!error.empty()) return {error};
    if (!(args >> name >> plane >> k)) return {"uso: shear <objeto> xy|xz|yx|yz|zx|zy k"};
    const auto shear = kShears.find(plane);
    if (shear == kShears.end()) return {"par de eixos invalido: use xy, xz, yx, yz, zx ou zy"};
    const auto target = resolve(session, name);
    if (!target) return notFound(name);
    // Padrao: centro da base, o pe do objeto fica parado e o topo inclina.
    const Vec3 pivot = chosen.value_or(baseCenterOf(target->box));
    return applyTransform(session, *target, around(pivot, shear->second(k)),
                          "cisalhamento " + plane + ", pivo " + format(pivot));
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

// Troca a cor do objeto: `kd` vira a cor pedida e `ka` acompanha na mesma proporcao que
// tinha antes. O brilho (ks) nao muda. Uma textura, se houver, e removida.
CommandResult cmdColor(Session& session, std::istringstream& args) {
    std::string name;
    Color color;
    if (!(args >> name) || !readVec3(args, color)) return {"uso: color <objeto> r g b   (de 0 a 1)"};
    if (std::min({color.x, color.y, color.z}) < 0 || std::max({color.x, color.y, color.z}) > 1) {
        return {"cada componente da cor vai de 0 a 1 (ex.: azul = 0 0 1)"};
    }
    const auto target = resolve(session, name);
    if (!target) return notFound(name);
    const auto sum = [](const Color& c) { return c.x + c.y + c.z; };
    bool hadTexture = false;
    for (const std::string& part : target->names) {
        Material material = session.scene.find(part)->material;
        // Com textura, `ka` ja e a fracao ambiente da cor; sem ela, e a razao ka / kd.
        double ambient = sum(material.ka) / 3;
        if (!material.texture && sum(material.kd) > 0) ambient = sum(material.ka) / sum(material.kd);
        hadTexture = hadTexture || material.texture;
        material.kd = color;
        material.ka = color * ambient;
        material.texture = nullptr;
        session.scene.setMaterial(part, material);
    }
    return {"ok: cor " + format(color) + " em \"" + name + "\" (" +
                std::to_string(target->names.size()) + " peca(s))" +
                (hadTexture ? "; a textura foi removida" : ""),
            true};
}

// Uma luz da cena pelo nome do terminal (point_1, spot_2, dir_1, ambient). Os ponteiros que
// nao se aplicam ao tipo ficam nulos (ex.: a direcional nao tem posicao).
struct LightRef {
    std::string name;
    Color* intensity = nullptr;
    Vec3* position = nullptr;
    Vec3* direction = nullptr;
    double* cutoff = nullptr;
    double* exponent = nullptr;
};

std::vector<LightRef> lightsOf(Scene& scene) {
    std::vector<LightRef> lights;
    lights.push_back({"ambient", &scene.ambientLight});
    int n = 0;
    for (PointLight& l : scene.lights) {
        lights.push_back({"point_" + std::to_string(++n), &l.intensity, &l.position});
    }
    n = 0;
    for (DirectionalLight& l : scene.directionalLights) {
        lights.push_back({"dir_" + std::to_string(++n), &l.intensity, nullptr, &l.direction});
    }
    n = 0;
    for (SpotLight& l : scene.spotLights) {
        lights.push_back({"spot_" + std::to_string(++n), &l.intensity, &l.position, &l.direction,
                          &l.cutoffDegrees, &l.exponent});
    }
    return lights;
}

std::string describeLight(const Session& session, const LightRef& light) {
    std::string text = light.name + ":";
    if (light.position) text += " pos " + format(*light.position);
    if (light.direction) text += " dir " + format(*light.direction);
    if (light.cutoff) {
        char cone[64];
        std::snprintf(cone, sizeof(cone), " cutoff %.1f exp %.1f", *light.cutoff, *light.exponent);
        text += cone;
    }
    const auto off = session.lightsOff.find(light.name);
    return text + " color " + format(off == session.lightsOff.end() ? *light.intensity : off->second) +
           (off == session.lightsOff.end() ? "" : " (apagada)");
}

// Apagar e por a intensidade em zero; o valor antigo fica guardado para o `on`.
void switchLight(Session& session, const LightRef& light, bool on) {
    const auto off = session.lightsOff.find(light.name);
    if (on && off != session.lightsOff.end()) {
        *light.intensity = off->second;
        session.lightsOff.erase(off);
    } else if (!on && off == session.lightsOff.end()) {
        session.lightsOff[light.name] = *light.intensity;
        *light.intensity = {};
    }
}

CommandResult cmdLight(Session& session, std::istringstream& args) {
    static const char* const kUsage =
        "uso: light                         lista as luzes\n"
        "     light <luz>|all on|off        acende ou apaga\n"
        "     light <luz> pos x y z         posicao (pontual e spot)\n"
        "     light <luz> dir x y z         direcao (direcional e spot)\n"
        "     light <luz> cutoff graus      meia-abertura do cone (spot)\n"
        "     light <luz> exp n             concentracao no centro do cone (spot)\n"
        "     light <luz> color r g b       intensidade";
    const std::vector<LightRef> lights = lightsOf(session.scene);
    std::string name, field;
    if (!(args >> name)) {
        std::string text = std::to_string(lights.size()) + " luzes:";
        for (const LightRef& light : lights) text += "\n  " + describeLight(session, light);
        return {text};
    }
    args >> field;
    if (name == "all") {
        if (field != "on" && field != "off") return {kUsage};
        for (const LightRef& light : lights) switchLight(session, light, field == "on");
        return {field == "on" ? "ok: todas as luzes acesas" : "ok: todas as luzes apagadas", true};
    }
    const LightRef* light = nullptr;
    for (const LightRef& candidate : lights) {
        if (candidate.name == name) light = &candidate;
    }
    if (!light) return {"luz \"" + name + "\" nao existe (use: light)"};
    if (field.empty()) return {describeLight(session, *light)};

    Vec3 v;
    double number = 0;
    if (field == "on" || field == "off") {
        switchLight(session, *light, field == "on");
    } else if (field == "pos") {
        if (!light->position) return {name + " nao tem posicao" + (light->direction ? ": e direcional, use dir" : "")};
        if (!readVec3(args, v)) return {kUsage};
        *light->position = v;
    } else if (field == "dir") {
        if (!light->direction) return {name + " nao tem direcao" + (light->position ? ": e pontual, ilumina para todos os lados" : "")};
        if (!readVec3(args, v)) return {kUsage};
        if (length(v) == 0) return {"a direcao nao pode ser nula"};
        *light->direction = v;
    } else if (field == "cutoff") {
        if (!light->cutoff) return {name + " nao tem cone: so as spots tem cutoff"};
        if (!(args >> number)) return {kUsage};
        if (number <= 0 || number > 90) return {"o cutoff e a meia-abertura: entre 0 e 90 graus"};
        *light->cutoff = number;
    } else if (field == "exp") {
        if (!light->exponent) return {name + " nao tem cone: so as spots tem exp"};
        if (!(args >> number)) return {kUsage};
        if (number < 0) return {"o expoente nao pode ser negativo"};
        *light->exponent = number;
    } else if (field == "color") {
        if (!readVec3(args, v)) return {kUsage};
        if (std::min({v.x, v.y, v.z}) < 0) return {"a intensidade nao pode ser negativa"};
        session.lightsOff.erase(name);  // dar uma cor nova acende a luz
        *light->intensity = v;
    } else {
        return {kUsage};
    }
    return {"ok: " + describeLight(session, *light), true};
}

CommandResult cmdPick(Session& session, std::istringstream& args) {
    int column = 0, row = 0;
    if (!(args >> column >> row)) return {"uso: pick coluna linha   (0,0 = canto superior esquerdo)"};
    const auto result = pick(session.scene, session.camera, column, row, session.width, session.height);
    if (!result) return {"pixel (" + std::to_string(column) + ", " + std::to_string(row) + "): fundo"};
    session.lastPick = result->point;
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

// Comandos que o `undo` desfaz. A camera fica de fora: para ela existem as vistas.
bool changesScene(const std::string& command) {
    static const char* const kCommands[] = {"translate", "moveto", "rotate", "scale", "shear",
                                            "mirror",    "color",  "light",  "reset"};
    return std::any_of(std::begin(kCommands), std::end(kCommands),
                       [&](const char* name) { return command == name; });
}

CommandResult cmdUndo(Session& session) {
    if (session.undoStack.empty()) return {"nada para desfazer"};
    session.scene = std::move(session.undoStack.back().scene);
    session.lightsOff = std::move(session.undoStack.back().lightsOff);
    session.undoStack.pop_back();
    return {"ok: ultima mudanca desfeita (restam " + std::to_string(session.undoStack.size()) + ")", true};
}

// Cena e camera como no inicio do programa. O `undo` traz a cena de volta.
CommandResult cmdReset(Session& session) {
    session.scene = buildCoffeeShop();
    session.lightsOff.clear();
    session.camera = *findView("final");
    return {"ok: cena e camera como no inicio", true};
}

CommandResult cmdInfo(const Session& session, std::istringstream& args) {
    std::string name;
    if (!(args >> name)) return {"uso: info <objeto>"};
    const auto target = resolve(session, name);
    if (!target) return notFound(name);
    return {"\"" + name + "\" (" + std::to_string(target->names.size()) + " peca(s)): caixa " +
            format(target->box.min) + " a " + format(target->box.max) + ", centro " +
            format(centerOf(target->box))};
}

}  // namespace

std::string helpText() {
    return "Comandos (rotate, scale e shear usam o proprio objeto como referencia; para escolher\n"
           "outro ponto, termine com: pivot px py pz  ou  pivot pick = ponto do ultimo pick):\n"
           "  undo | reset                       desfaz a ultima mudanca | volta ao inicio\n"
           "  list                               nomes dos objetos (nome* = objeto com todas as pecas)\n"
           "  info <obj>                         caixa envolvente do objeto\n"
           "  translate <obj> dx dy dz           translacao\n"
           "  moveto <obj> x z | x y z           leva o centro da base ate o ponto\n"
           "  rotate <obj> x|y|z graus           rotacao em um eixo\n"
           "  rotate <obj> axis ax ay az graus   rotacao em eixo arbitrario, quaternio\n"
           "  scale <obj> s | sx sy sz           escala\n"
           "  shear <obj> xy|xz|yx|yz|zx|zy k    cisalhamento\n"
           "  mirror <obj> px py pz nx ny nz     espelho no plano ponto+normal\n"
           "  color <obj> r g b                  cor, de 0 a 1\n"
           "  light [<luz> ...]                  lista as luzes\n"
           "  light <luz>|all on|off             acende ou apaga\n"
           "  light <luz> pos|dir|color x y z    muda a luz; cutoff graus | exp n = cone da spot\n"
           "  pick coluna linha                  objeto e ponto 3D no pixel\n"
           "  camera [eye|at|up x y z | d v | window xmin xmax ymin ymax]  \n"
           "  zoom fator                         < 1 zoom in, > 1 zoom out\n"
           "  projection perspective|ortho|oblique [angulo fator]  \n"
           "  view [nome]                        vistas prontas (fuga1, fuga2, fuga3, ...)\n"
           "  render [arquivo.png]               grava a imagem de novo\n"
           "  help | quit";
}

namespace {
CommandResult dispatch(Session& session, const std::string& line) {
    std::istringstream args(line);
    std::string command;
    if (!(args >> command) || command[0] == '#') return {};

    if (command == "translate") return cmdTranslate(session, args);
    if (command == "moveto") return cmdMoveTo(session, args);
    if (command == "color") return cmdColor(session, args);
    if (command == "light") return cmdLight(session, args);
    if (command == "rotate") return cmdRotate(session, args);
    if (command == "scale") return cmdScale(session, args);
    if (command == "shear") return cmdShear(session, args);
    if (command == "mirror") return cmdMirror(session, args);
    if (command == "pick") return cmdPick(session, args);
    if (command == "camera") return cmdCamera(session, args);
    if (command == "zoom") return cmdZoom(session, args);
    if (command == "projection") return cmdProjection(session, args);
    if (command == "view") return cmdView(session, args);
    if (command == "undo") return cmdUndo(session);
    if (command == "reset") return cmdReset(session);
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
}  // namespace

CommandResult execute(Session& session, const std::string& line) {
    std::string command;
    std::istringstream(line) >> command;
    if (!changesScene(command)) return dispatch(session, line);

    // Guarda a cena antes; so entra na pilha se o comando mudou mesmo alguma coisa.
    constexpr std::size_t kMaxUndo = 100;
    SceneSnapshot before{session.scene.clone(), session.lightsOff};
    CommandResult result = dispatch(session, line);
    if (!result.rerender) return result;
    session.undoStack.push_back(std::move(before));
    if (session.undoStack.size() > kMaxUndo) session.undoStack.erase(session.undoStack.begin());
    return result;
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
