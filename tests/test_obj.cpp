#include <cstdio>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

#include "Check.h"
#include "io/ObjLoader.h"

namespace {
std::string writeTemp(const std::string& name, const std::string& content) {
    const std::string path = (std::filesystem::temp_directory_path() / name).string();
    std::ofstream(path) << content;
    return path;
}

bool loadThrows(const std::string& path) {
    try {
        loadObj(path);
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

// Quadrado no plano z = 1 com vt, formato v/vt/vn, e um comentario.
const char* kQuad =
    "# quadrado\n"
    "v 0 0 1\nv 2 0 1\nv 2 3 1\nv 0 3 1\n"
    "vt 0 0\nvt 1 0\nvt 1 1\nvt 0 1\n"
    "vn 0 0 1\n"
    "usemtl qualquer\n"
    "f 1/1/1 2/2/1 3/3/1 4/4/1\n";

void quadIsTriangulatedWithUv() {
    const std::string path = writeTemp("cg_quad.obj", kQuad);
    const TriangleMesh mesh = loadObj(path);
    const AABB box = mesh.bounds();
    CHECK_NEAR(box.min.x, 0);
    CHECK_NEAR(box.max.x, 2);
    CHECK_NEAR(box.max.y, 3);

    // O quadrado vira dois triangulos: o raio atinge os dois lados da diagonal.
    HitRecord hit;
    CHECK(mesh.intersect({{1.5, 0.5, 5}, {0, 0, -1}}, 1e-4, 1e9, hit));
    CHECK_NEAR(hit.u, 0.75);  // x = 1.5 de 0..2
    CHECK_NEAR(hit.v, 1.0 / 6.0);  // y = 0.5 de 0..3
    HitRecord other;
    CHECK(mesh.intersect({{0.5, 2.5, 5}, {0, 0, -1}}, 1e-4, 1e9, other));
    CHECK_NEAR(other.u, 0.25);
    CHECK_NEAR(other.v, 2.5 / 3.0);
    std::remove(path.c_str());
}

void negativeIndicesAndFormats() {
    const std::string path = writeTemp("cg_neg.obj",
        "v 0 0 0\nv 1 0 0\nv 0 1 0\n"
        "f -3 -2 -1\n"          // so vertices, indices negativos
        "f 1//1 2//1 3//1\n");  // v//vn
    const TriangleMesh mesh = loadObj(path);
    HitRecord hit;
    CHECK(mesh.intersect({{0.2, 0.2, 3}, {0, 0, -1}}, 1e-4, 1e9, hit));
    CHECK_NEAR(hit.u, 0.0);  // sem vt: UV fica 0
    std::remove(path.c_str());
}

void faceWithoutVtMixedWithVt() {
    const std::string path = writeTemp("cg_mixed.obj",
        "v 0 0 0\nv 1 0 0\nv 0 1 0\nv 5 0 0\nv 6 0 0\nv 5 1 0\n"
        "vt 0.5 0.5\n"
        "f 1/1 2/1 3/1\n"
        "f 4 5 6\n");
    const TriangleMesh mesh = loadObj(path);  // nao pode lancar
    HitRecord hit;
    CHECK(mesh.intersect({{5.2, 0.2, 3}, {0, 0, -1}}, 1e-4, 1e9, hit));
    CHECK_NEAR(hit.u, 0.0);
    CHECK(mesh.intersect({{0.2, 0.2, 3}, {0, 0, -1}}, 1e-4, 1e9, hit));
    CHECK_NEAR(hit.u, 0.5);
    std::remove(path.c_str());
}

void invalidFilesThrow() {
    CHECK(loadThrows((std::filesystem::temp_directory_path() / "nao_existe_cg.obj").string()));
    CHECK(loadThrows(writeTemp("cg_bad1.obj", "v 0 0 0\nv 1 0 0\nf 1 2 9\n")));      // indice fora
    CHECK(loadThrows(writeTemp("cg_bad2.obj", "v 0 0 0\nv 1 0 0\nf 1 2\n")));        // 2 vertices
    CHECK(loadThrows(writeTemp("cg_bad3.obj", "v 0 0 0\nv 1 0 0\nv 0 1 0\nf 0 1 2\n")));  // indice 0
    CHECK(loadThrows(writeTemp("cg_bad4.obj", "v 0 0 0\nv 1 0\n")));                // vertice incompleto
    CHECK(loadThrows(writeTemp("cg_bad5.obj", "v 0 0 0\n")));                       // sem faces
    CHECK(loadThrows(writeTemp("cg_bad6.obj", "v 0 0 0\nv 1 0 0\nv 0 1 0\nf a b c\n")));
    for (int i = 1; i <= 6; ++i) {
        std::remove((std::filesystem::temp_directory_path() / ("cg_bad" + std::to_string(i) + ".obj")).string().c_str());
    }
}

void placeMeshFitsHeightAndBase() {
    const std::string path = writeTemp("cg_place.obj",
        "v -10 -4 -10\nv 10 -4 -10\nv 10 6 10\nv -10 6 10\nf 1 2 3 4\n");
    TriangleMesh mesh = loadObj(path);
    placeMesh(mesh, Vec3(3, 1, 2), 0.5);  // altura 10 -> 0.5 (escala 0.05)
    const AABB box = mesh.bounds();
    CHECK_NEAR(box.min.y, 1.0);
    CHECK_NEAR(box.max.y, 1.5);
    CHECK_NEAR((box.min.x + box.max.x) / 2, 3.0);
    CHECK_NEAR((box.min.z + box.max.z) / 2, 2.0);
    CHECK_NEAR(box.max.x - box.min.x, 1.0);  // 20 * 0.05, escala uniforme

    bool threw = false;
    try {
        placeMesh(mesh, Vec3(0, 0, 0), 0.0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
    std::remove(path.c_str());
}
}  // namespace

int main() {
    quadIsTriangulatedWithUv();
    negativeIndicesAndFormats();
    faceWithoutVtMixedWithVt();
    invalidFilesThrow();
    placeMeshFitsHeightAndBase();
    return 0;
}
