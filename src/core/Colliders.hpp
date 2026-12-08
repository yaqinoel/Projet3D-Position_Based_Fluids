#pragma once

#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <random>
#include <vector>
#include <glm/gtc/quaternion.hpp>

#include "GeometryVolume.hpp"

struct Transform {
    glm::vec3 position{0.0f};
    glm::vec3 scale{1.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};

    // transform a local collider point into world space
    glm::vec3 toWorldPoint(const glm::vec3& local) const {
        return position + rotation * (scale * local);
    }

    // undo translation and the unit quaternion rotation
    glm::vec3 toLocalPoint(const glm::vec3& world) const {
        return (glm::conjugate(rotation) * (world - position)) / scale;
    }

    // transform a local surface normal into a unit world normal
    glm::vec3 toWorldNormal(const glm::vec3& localNormal) const {
        return glm::normalize(rotation * (localNormal / scale));
    }
};

struct BoxContainer {
    Transform transform;
    glm::vec3 halfSize;
};

struct PlaneCollider {
    Transform transform;
    glm::vec2 halfSize{1.0f, 1.0f};
};

struct SphereContainer {
    Transform transform;
    float radius = 1.0f;
};

class MeshCollider {
public:
    MeshCollider(Transform pose, MeshVolume volume);

    Transform transform;
    const MeshVolume& getVolume() const;

private:
    MeshVolume volume;
};

struct ColliderSet {
    std::vector<PlaneCollider> planes;
    std::vector<BoxContainer> boxContainers;
    std::vector<SphereContainer> sphereContainers;
    std::vector<MeshCollider> meshColliders;

    bool allowsPosition(const glm::vec3& point) const;
    glm::vec3 projectPosition(const glm::vec3& from, glm::vec3 predicted, std::mt19937& rng) const;
};
