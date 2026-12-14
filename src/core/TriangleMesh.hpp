#pragma once
#include <vector>
#include <glm/glm.hpp>
#include <filesystem>

struct TriangleMesh {
    std::vector<glm::vec3> vertices;
    std::vector<glm::uvec3> triangles;
};

TriangleMesh loadTriangleMesh(const std::filesystem::path& file);