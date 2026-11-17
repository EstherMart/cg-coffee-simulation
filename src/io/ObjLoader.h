#pragma once
#include <string>

#include "geometry/TriangleMesh.h"
#include "math/Vec3.h"

// Le um arquivo Wavefront OBJ como malha de triangulos.
// Entende "v", "vt" e "f" (formatos v, v/vt, v/vt/vn e v//vn, indices negativos
// e poligonos, triangulados em leque). O resto (vn, mtllib, usemtl, o, g, s...)
// e ignorado: a malha usa normal por face. O "vt" do OBJ ja segue a convencao do
// HitRecord (v = 0 embaixo), entao vai direto para o UV das faces.
// Lanca std::runtime_error se o arquivo nao abrir ou tiver indice/face invalida.
TriangleMesh loadObj(const std::string& path);

// Escala (uniforme) a malha para ter `height` de altura em y e a move para que o
// centro da base da sua caixa fique em `baseCenter`. Util para encaixar um modelo
// de qualquer tamanho na cena. Lanca std::invalid_argument se a altura da malha
// ou `height` nao for positiva.
void placeMesh(TriangleMesh& mesh, const Vec3& baseCenter, double height);
