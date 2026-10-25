#include "scene/Scene.h"

const SceneObject* Scene::add(std::string name, std::unique_ptr<Shape> shape,
                              const Material& material) {
    objects_.push_back(
        std::make_unique<SceneObject>(SceneObject{std::move(name), std::move(shape), material}));
    return objects_.back().get();
}

const SceneObject* Scene::closestHit(const Ray& ray, double tMin, double tMax,
                                     HitRecord& hit) const {
    const SceneObject* closest = nullptr;
    for (const auto& object : objects_) {
        if (object->shape->intersect(ray, tMin, tMax, hit)) {
            closest = object.get();
            tMax = hit.t;
        }
    }
    return closest;
}

bool Scene::isOccluded(const Ray& ray, double tMin, double maxDistance) const {
    HitRecord unused;
    for (const auto& object : objects_) {
        if (object->shape->intersect(ray, tMin, maxDistance, unused)) return true;
    }
    return false;
}

void Scene::forEachObject(const std::function<void(const SceneObject&)>& visit) const {
    for (const auto& object : objects_) visit(*object);
}
