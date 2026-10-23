#pragma once
#include "geometry/HitRecord.h"
#include "scene/Scene.h"

// Cor no ponto atingido: ambiente + difusa + especular (Phong), com sombras.
Color shade(const Scene& scene, const Ray& ray, const HitRecord& hit, const Material& material);
