#pragma once
#include "camera/Camera.h"
#include "io/Image.h"
#include "scene/Scene.h"

// Ray casting: um raio primario por pixel.
Image render(const Scene& scene, const Camera& camera, int width, int height);
