#include "scene/Scene.h"

#include "geometry/AffineShape.h"

const SceneObject* Scene::add(std::string name, std::unique_ptr<Shape> shape,
                              const Material& material, bool castsShadow) {
    objects_.push_back(std::make_unique<SceneObject>(
        SceneObject{std::move(name), std::move(shape), material, {}, castsShadow}));
    objects_.back()->box = objects_.back()->shape->bounds();
    return objects_.back().get();
}

const SceneObject* Scene::closestHit(const Ray& ray, double tMin, double tMax,
                                     HitRecord& hit) const {
    const SceneObject* closest = nullptr;
    for (const auto& object : objects_) {
        // Caixa envolvente: descarta de graca o objeto que o raio nem chega perto.
        if (!object->box.intersects(ray, tMin, tMax)) continue;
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
        if (!object->castsShadow) continue;
        if (!object->box.intersects(ray, tMin, maxDistance)) continue;
        if (object->shape->intersect(ray, tMin, maxDistance, unused)) return true;
    }
    return false;
}

void Scene::forEachObject(const std::function<void(const SceneObject&)>& visit) const {
    for (const auto& object : objects_) visit(*object);
}

const SceneObject* Scene::find(const std::string& name) const {
    for (const auto& object : objects_) {
        if (object->name == name) return object.get();
    }
    return nullptr;
}

TransformResult Scene::transformObject(const std::string& name, const Mat4& m) {
    for (auto& object : objects_) {
        if (object->name != name) continue;
        if (!object->shape->canTransform(m)) {
            auto affine = std::make_unique<AffineShape>(object->shape->clone());
            if (!affine->canTransform(m)) return TransformResult::NotSupported;
            object->shape = std::move(affine);
        }
        object->shape->transform(m);
        object->box = object->shape->bounds();  // a caixa acompanha a forma
        return TransformResult::Applied;
    }
    return TransformResult::NotFound;
}

Scene Scene::clone() const {
    Scene copy;
    copy.ambientLight = ambientLight;
    copy.lights = lights;
    copy.directionalLights = directionalLights;
    copy.spotLights = spotLights;
    for (const auto& object : objects_) {
        copy.objects_.push_back(std::make_unique<SceneObject>(
            SceneObject{object->name, object->shape->clone(), object->material, object->box,
                        object->castsShadow}));
    }
    return copy;
}

bool Scene::setMaterial(const std::string& name, const Material& material) {
    for (auto& object : objects_) {
        if (object->name != name) continue;
        object->material = material;
        return true;
    }
    return false;
}
