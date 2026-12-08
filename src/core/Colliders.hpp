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
    glm::vec3 worldScale{1.0f}; // applied after rotation, around position

    // transform a local collider point into world space
    glm::vec3 toWorldPoint(const glm::vec3& local) const {
        return position + worldScale * (rotation * (scale * local));
    }

    // undo the world transform to recover a local point
    glm::vec3 toLocalPoint(const glm::vec3& world) const {
        const auto offset = (world - position) / worldScale;
        return (glm::conjugate(rotation) * offset) / scale;
    }

    // apply the inverse transpose before normalizing the normal
    glm::vec3 toWorldNormalUnnormalized(const glm::vec3& localNormal) const {
        return (rotation * (localNormal / scale)) / worldScale;
    }

    // transform a local surface normal into a unit world normal
    glm::vec3 toWorldNormal(const glm::vec3& localNormal) const {
        return glm::normalize(toWorldNormalUnnormalized(localNormal));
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
