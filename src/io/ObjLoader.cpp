#include "io/ObjLoader.h"

#include <array>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "transform/Transform.h"

namespace {
// Um canto de face: indices (ja base 0) de vertice e de textura (-1 = sem vt).
struct Corner {
    int vertex;
    int texture;
};

[[noreturn]] void fail(const std::string& path, int line, const std::string& what) {
    throw std::runtime_error(path + ":" + std::to_string(line) + ": " + what);
}

// Converte um indice do OBJ (base 1, ou negativo contando do fim) para base 0.
int resolveIndex(int index, std::size_t count, const std::string& path, int line) {
    const int resolved = index > 0 ? index - 1 : static_cast<int>(count) + index;
    if (index == 0 || resolved < 0 || resolved >= static_cast<int>(count)) {
        fail(path, line, "indice " + std::to_string(index) + " fora do intervalo");
    }
    return resolved;
}

// "v", "v/vt", "v/vt/vn" ou "v//vn".
Corner parseCorner(const std::string& token, std::size_t vertexCount, std::size_t textureCount,
                   const std::string& path, int line) {
    std::vector<std::string> parts;
    std::stringstream stream(token);
    for (std::string part; std::getline(stream, part, '/');) parts.push_back(part);
    if (!token.empty() && token.back() == '/') parts.emplace_back();
    if (parts.empty() || parts[0].empty()) fail(path, line, "face invalida: " + token);

    Corner corner{};
    try {
        corner.vertex = resolveIndex(std::stoi(parts[0]), vertexCount, path, line);
        corner.texture = -1;
        if (parts.size() > 1 && !parts[1].empty()) {
            corner.texture = resolveIndex(std::stoi(parts[1]), textureCount, path, line);
        }
    } catch (const std::invalid_argument&) {
        fail(path, line, "face invalida: " + token);
    }
    return corner;
}
}  // namespace

TriangleMesh loadObj(const std::string& path) {
    std::ifstream file(path);
    if (!file) throw std::runtime_error("nao foi possivel abrir " + path);

    std::vector<Vec3> vertices;
    std::vector<TexCoord> texCoords;
    std::vector<std::array<int, 3>> faces;
    std::vector<TriangleMesh::FaceUv> faceUvs;
    bool anyUv = false;

    std::string text;
    for (int line = 1; std::getline(file, text); ++line) {
        std::istringstream in(text);
        std::string key;
        if (!(in >> key)) continue;  // linha vazia

        if (key == "v") {
            Vec3 v;
            if (!(in >> v.x >> v.y >> v.z)) fail(path, line, "vertice invalido");
            vertices.push_back(v);
        } else if (key == "vt") {
            TexCoord t;
            if (!(in >> t.u >> t.v)) fail(path, line, "textura invalida");
            texCoords.push_back(t);
        } else if (key == "f") {
            std::vector<Corner> corners;
            for (std::string token; in >> token;) {
                corners.push_back(parseCorner(token, vertices.size(), texCoords.size(), path, line));
            }
            if (corners.size() < 3) fail(path, line, "face com menos de 3 vertices");

            // Leque: (0, i, i + 1) para cada i. Cantos sem vt ficam com UV 0.
            for (std::size_t i = 1; i + 1 < corners.size(); ++i) {
                const Corner tri[3] = {corners[0], corners[i], corners[i + 1]};
                faces.push_back({tri[0].vertex, tri[1].vertex, tri[2].vertex});
                TriangleMesh::FaceUv uv;
                for (int k = 0; k < 3; ++k) {
                    if (tri[k].texture >= 0) {
                        uv[k] = texCoords[tri[k].texture];
                        anyUv = true;
                    }
                }
                faceUvs.push_back(uv);
            }
        }
    }
    if (faces.empty()) throw std::runtime_error(path + ": nenhuma face encontrada");

    if (!anyUv) faceUvs.clear();  // sem vt em lugar nenhum: UV fica 0
    return TriangleMesh(std::move(vertices), std::move(faces), std::move(faceUvs));
}

void placeMesh(TriangleMesh& mesh, const Vec3& baseCenter, double height) {
    const AABB box = mesh.bounds();
    const double currentHeight = box.max.y - box.min.y;
    if (!(currentHeight > 0) || !(height > 0)) {
        throw std::invalid_argument("placeMesh: altura precisa ser positiva");
    }
    const Vec3 centerOfBase((box.min.x + box.max.x) / 2, box.min.y, (box.min.z + box.max.z) / 2);
    mesh.transform(translate(baseCenter) * scale(height / currentHeight) * translate(-centerOfBase));
}
