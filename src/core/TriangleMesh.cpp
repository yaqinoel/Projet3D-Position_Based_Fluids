#include "TriangleMesh.hpp"

#include <fstream>
#include <stdexcept>
#include <tiny_obj_loader.h>

// read vertices and triangulated faces from an OBJ file
TriangleMesh loadTriangleMesh(const std::filesystem::path &file) {
    std::ifstream input(file);
    if (!input) {
        throw std::runtime_error("Cannot open OBJ: " + file.u8string());
    }

    tinyobj::attrib_t attributes;
    std::vector<tinyobj::shape_t> shapes;
    std::vector<tinyobj::material_t> materials;
    std::string warning;
    std::string error;

    constexpr bool triangulate = true;
    if (!tinyobj::LoadObj(&attributes, &shapes, &materials, &warning, &error, &input, nullptr, triangulate)) {
        throw std::runtime_error("Cannot parse OBJ: " + file.u8string() + "\n" + error);
    }

    TriangleMesh triangleMesh;
    const auto& positions = attributes.vertices;
    triangleMesh.vertices.reserve(positions.size() / 3);

    for (std::size_t i = 0; i < positions.size(); i += 3) {
        triangleMesh.vertices.emplace_back(positions[i], positions[i + 1], positions[i + 2]);
    }

    for (const auto& shape : shapes) {
        const auto& mesh = shape.mesh;
        std::size_t offset = 0;

        for (const auto faceSize : mesh.num_face_vertices) {
            if (faceSize != 3 || offset + 3 > mesh.indices.size()) {
                throw std::runtime_error("Invalid triangulated OBJ face");
            }

            glm::uvec3 triangle{0u};
            for (int corner = 0; corner < 3; ++corner) {
                const int index = mesh.indices[offset + corner].vertex_index;
                if (index < 0 || static_cast<std::size_t>(index) >= triangleMesh.vertices.size()) {
                    throw std::runtime_error("OBJ vertex index out of range");
                }
                triangle[corner] = static_cast<unsigned int>(index);
            }

            triangleMesh.triangles.push_back(triangle);
            offset += 3;
        }
    }

    return triangleMesh;
}
