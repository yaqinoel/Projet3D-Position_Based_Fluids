#include "GeometryVolume.hpp"
#include <glm/common.hpp>
#include <cmath>
#include <glm/ext/scalar_constants.hpp>
#include <glm/geometric.hpp>
#include <limits>
#include <map>
#include <stdexcept>
#include <utility>
#include "TriangleMesh.hpp"

// compute the bounds of an axis-aligned box
Aabb getBounds(const BoxVolume& box) {
    return {box.center - box.halfSize, box.center + box.halfSize};
}

// compute the axis-aligned bounds of a sphere
Aabb getBounds(const SphereVolume& sphere) {
    return {sphere.center - sphere.radius, sphere.center + sphere.radius};
}

// test a point against the box limits on each axis
bool contains(const BoxVolume& box, const glm::vec3& point) {
    const auto offset = point - box.center;

    return std::abs(offset.x) <= box.halfSize.x
        && std::abs(offset.y) <= box.halfSize.y
        && std::abs(offset.z) <= box.halfSize.z;
}

// test a point against the sphere radius
bool contains(const SphereVolume& sphere, const glm::vec3& point) {
    const auto offset = point - sphere.center;
    return glm::length(offset) <= sphere.radius;
}

// store the mesh, validate its faces, and cache bounds and normals
MeshVolume::MeshVolume(std::vector<glm::vec3> inputVertices, std::vector<glm::uvec3> inputTriangles)
    : mesh{std::move(inputVertices), std::move(inputTriangles)} {
    if (mesh.vertices.empty() || mesh.triangles.empty()) {
        throw std::invalid_argument("MeshVolume requires vertices and triangles");
    }
    bounds = {mesh.vertices.front(), mesh.vertices.front()};
    for (const auto& vertex : mesh.vertices) {
        bounds.min = glm::min(bounds.min, vertex);
        bounds.max = glm::max(bounds.max, vertex);
    }
    faceNormals.reserve(mesh.triangles.size());

    for (const auto& face : mesh.triangles) {
        if (face.x >= mesh.vertices.size() || face.y >= mesh.vertices.size() || face.z >= mesh.vertices.size()) {
            throw std::invalid_argument("Triangle index out of range");
        }

        const glm::dvec3 a(mesh.vertices[face.x]);
        const glm::dvec3 b(mesh.vertices[face.y]);
        const glm::dvec3 c(mesh.vertices[face.z]);
        const auto normal = glm::cross(b - a, c - a);
        const double length = glm::length(normal);

        if (!std::isfinite(length) || length == 0.0) {
            throw std::invalid_argument("Invalid triangle normal");
        }

        faceNormals.push_back(glm::vec3(normal / length));
    }
}

// return the cached local mesh bounds
const Aabb& MeshVolume::getBounds() const {
    return bounds;
}


// check whether a point lies on a triangle within the tolerance
bool onTriangle(const glm::dvec3& p,
                const glm::dvec3& a,
                const glm::dvec3& b,
                const glm::dvec3& c,
                const glm::dvec3& normal,
                double tolerance) {
    if (std::abs(glm::dot(p - a, normal)) > tolerance) {
        return false;
    }

    const auto onInnerSide = [&](const glm::dvec3& start,
                                 const glm::dvec3& end) {
        const auto edge = end - start;
        const double side = glm::dot(glm::cross(edge, p - start), normal);
        return side >= -tolerance * glm::length(edge);
    };

    return onInnerSide(a, b) && onInnerSide(b, c) && onInnerSide(c, a);
}

// find the closest point on a finite triangle edge
glm::vec3 closestOnEdge(const glm::vec3& point, const glm::vec3& a, const glm::vec3& b) {
    const glm::vec3 edge = b - a;
    const float t = glm::clamp(glm::dot(point - a, edge) / glm::dot(edge, edge), 0.0f, 1.0f);
    return a + t * edge;
}

// test for an interior point, optionally counting points on the surface
bool MeshVolume::contains(const glm::vec3& point, bool includeSurface) const {
    // reject points outside the bounding box first
    if (point.x < bounds.min.x || point.x > bounds.max.x
        || point.y < bounds.min.y || point.y > bounds.max.y
        || point.z < bounds.min.z || point.z > bounds.max.z) {
        return false;
        }

    const glm::dvec3 p(point);
    double solidAngle = 0.0;
    const double tolerance = 1e-7 * glm::length(glm::dvec3(bounds.max) - glm::dvec3(bounds.min));

    for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& face = mesh.triangles[i];
        const glm::dvec3 a(mesh.vertices[face.x]);
        const glm::dvec3 b(mesh.vertices[face.y]);
        const glm::dvec3 c(mesh.vertices[face.z]);

        if (onTriangle(p, a, b, c, glm::dvec3(faceNormals[i]), tolerance)) {
            return includeSurface;
        }

        const auto u = a - p;
        const auto v = b - p;
        const auto w = c - p;
        const double lu = glm::length(u);
        const double lv = glm::length(v);
        const double lw = glm::length(w);

        const double numerator = glm::dot(u, glm::cross(v, w));
        const double denominator = lu * lv * lw
            + glm::dot(u, v) * lw
            + glm::dot(v, w) * lu
            + glm::dot(w, u) * lv;

        // sum the signed solid angles to classify the point
        solidAngle += 2.0 * std::atan2(numerator, denominator);
    }

    return std::abs(solidAngle) > 2.0f * glm::pi<float>();
}


// return the vertices and triangles in local coordinates
const TriangleMesh& MeshVolume::getMesh() const {
    return mesh;
}

// check that each mesh edge is shared by two consistently wound faces
void MeshVolume::validateClosedSurface() const {
    std::map<std::pair<unsigned int, unsigned int>, std::pair<int, int>> edges;
    for (const auto& face : mesh.triangles) {
        for (int i = 0; i < 3; ++i) {
            const unsigned int a = face[i];
            const unsigned int b = face[(i + 1) % 3];
            auto& count = edges[a < b ? std::make_pair(a, b) : std::make_pair(b, a)];
            if (a < b) ++count.first;
            else ++count.second;
        }
    }

    for (const auto& edge : edges) {
        if (edge.second != std::make_pair(1, 1)) {
            throw std::invalid_argument("MeshCollider requires a closed, consistently wound mesh");
        }
    }
}

// find the nearest triangle hit within the current segment limit
bool MeshVolume::firstIntersection(const glm::vec3& from, const glm::vec3& to,
                                   float& fraction, glm::vec3& normal) const {
    // skip triangle tests when the segment bounds miss the mesh
    const glm::vec3 min = glm::min(from, to);
    const glm::vec3 max = glm::max(from, to);
    if (glm::any(glm::lessThan(max, bounds.min)) || glm::any(glm::greaterThan(min, bounds.max))) {
        return false;
    }

    const glm::dvec3 start(from);
    const glm::dvec3 direction = glm::dvec3(to) - start;
    const double tolerance = 1e-7 * glm::length(glm::dvec3(bounds.max) - glm::dvec3(bounds.min));
    bool hit = false;
    for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& face = mesh.triangles[i];
        const glm::dvec3 a(mesh.vertices[face.x]);
        const glm::dvec3 n(faceNormals[i]);
        const double denominator = glm::dot(direction, n);
        if (denominator == 0.0) continue;
        const double distance = glm::dot(start - a, n);
        const bool atStart = std::abs(distance) <= tolerance;
        const double t = atStart ? 0.0 : -distance / denominator;
        if (t < 0.0 || t > fraction) continue;

        const glm::dvec3 b(mesh.vertices[face.y]);
        const glm::dvec3 c(mesh.vertices[face.z]);
        if (!onTriangle(start + t * direction, a, b, c, n, tolerance)) continue;

        glm::vec3 contactNormal;
        if (atStart) {
            // use the face interior to determine which side leads out of the solid
            const auto center = (a + b + c) / 3.0;
            const auto probe = glm::vec3(center + 4.0 * tolerance * n);
            contactNormal = contains(probe) ? -faceNormals[i] : faceNormals[i];
            if (glm::dot(direction, glm::dvec3(contactNormal)) >= 0.0) continue;
        } else {
            contactNormal = denominator < 0.0 ? faceNormals[i] : -faceNormals[i];
        }
        fraction = static_cast<float>(t);
        normal = contactNormal;
        hit = true;
    }
    return hit;
}

// move an embedded point just beyond the nearest mesh surface
glm::vec3 MeshVolume::projectOutside(const glm::vec3& point) const {
    glm::vec3 closest{};
    glm::vec3 normal{};
    float bestDistanceSquared = std::numeric_limits<float>::infinity();
    const float size = glm::length(bounds.max - bounds.min);
    const float skin = 1e-5f * size;

    for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
        const auto& face = mesh.triangles[i];
        const glm::vec3 a = mesh.vertices[face.x];
        const glm::vec3 b = mesh.vertices[face.y];
        const glm::vec3 c = mesh.vertices[face.z];
        const auto consider = [&](const glm::vec3& candidate) {
            const auto offset = candidate - point;
            const float distanceSquared = glm::dot(offset, offset);
            if (distanceSquared < bestDistanceSquared) {
                closest = candidate;
                normal = faceNormals[i];
                bestDistanceSquared = distanceSquared;
            }
        };
        // use the projected face point or fall back to the edges
        const glm::vec3 projected = point - glm::dot(point - a, faceNormals[i]) * faceNormals[i];
        if (onTriangle(glm::dvec3(projected), glm::dvec3(a), glm::dvec3(b),
                       glm::dvec3(c), glm::dvec3(faceNormals[i]), skin * 0.01)) {
            consider(projected);
        } else {
            consider(closestOnEdge(point, a, b));
            consider(closestOnEdge(point, b, c));
            consider(closestOnEdge(point, c, a));
        }
    }

    if (bestDistanceSquared > skin * skin) {
        normal = glm::normalize(closest - point);
    }
    const glm::vec3 outside = closest + skin * normal;
    return contains(outside) ? closest - skin * normal : outside;
}

// load an OBJ and prepare its mesh volume for geometry queries
MeshVolume loadMeshVolume(const std::filesystem::path& file) {
    auto mesh = loadTriangleMesh(file);
    return MeshVolume(std::move(mesh.vertices), std::move(mesh.triangles));
}
