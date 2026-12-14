#pragma once

#include <glm/vec3.hpp>
#include <filesystem>
#include "TriangleMesh.hpp"
#include <vector>

struct Aabb {
    glm::vec3 min{0.0f};
    glm::vec3 max{0.0f};
};

struct BoxVolume {
    glm::vec3 center{0.0f};
    glm::vec3 halfSize{0.0f};
};

struct SphereVolume {
    glm::vec3 center{0.0f};
    float radius = 0.5f;
};

Aabb getBounds(const BoxVolume& box);
Aabb getBounds(const SphereVolume& sphere);

bool contains(const BoxVolume& box, const glm::vec3& point);
bool contains(const SphereVolume& sphere, const glm::vec3& point);

class MeshVolume {
public:
    MeshVolume(std::vector<glm::vec3> vertices, std::vector<glm::uvec3> triangles);
    const Aabb& getBounds() const;
    bool contains(const glm::vec3& point, bool includeSurface = true) const;
    const TriangleMesh& getMesh() const;
    void validateClosedSurface() const;
    bool firstIntersection(const glm::vec3& from, const glm::vec3& to,
                           float& fraction, glm::vec3& normal) const;
    glm::vec3 projectOutside(const glm::vec3& point) const;

private:
    TriangleMesh mesh;
    std::vector<glm::vec3> faceNormals;
    Aabb bounds;
};

MeshVolume loadMeshVolume(const std::filesystem::path& file);
