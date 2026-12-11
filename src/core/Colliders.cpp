#include "Colliders.hpp"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/vector_relational.hpp>
#include <utility>


// find a front-side crossing within the rectangular plane
bool hitPlane(const PlaneCollider& plane, const glm::vec3& from, const glm::vec3& to,
              float& fraction, glm::vec3& normal) {
    const auto start = plane.transform.toLocalPoint(from);
    const auto end = plane.transform.toLocalPoint(to);
    if (start.y < 0.0f || end.y >= 0.0f) return false;

    const float t = start.y / (start.y - end.y);
    const auto hit = glm::mix(start, end, t);
    if (t > fraction || glm::abs(hit.x) > plane.halfSize.x || glm::abs(hit.z) > plane.halfSize.y) {
        return false;
    }
    fraction = t;
    normal = plane.transform.toWorldNormal(glm::vec3(0.0f, 1.0f, 0.0f));
    return true;
}

// create a solid obstacle from a closed triangle mesh
MeshCollider::MeshCollider(Transform pose, MeshVolume volume)
    : transform(pose), volume(std::move(volume)) {
    this->volume.validateClosedSurface();
}

// return the local mesh volume used for collision and drawing
const MeshVolume& MeshCollider::getVolume() const {
    return volume;
}

// test whether a candidate particle can start at this point
bool ColliderSet::allowsPosition(const glm::vec3& point) const {
    for (const auto& box : boxContainers) {
        if (glm::any(glm::greaterThan(glm::abs(box.transform.toLocalPoint(point)), box.halfSize))) {
            return false;
        }
    }

    for (const auto& sphere : sphereContainers) {
        const auto local = sphere.transform.toLocalPoint(point);
        if (glm::dot(local, local) > sphere.radius * sphere.radius) return false;
    }

    for (const auto& mesh : meshColliders) {
        if (mesh.getVolume().contains(mesh.transform.toLocalPoint(point))) return false;
    }

    return true;
}

// resolve contacts along the motion segment and at its endpoint
glm::vec3 ColliderSet::projectPosition(const glm::vec3& from, glm::vec3 predicted, std::mt19937& rng) const {
    glm::vec3 start = from;
    constexpr int maxContacts = 4;
    for (int contact = 0; contact < maxContacts; ++contact) {
        const glm::vec3 motion = predicted - start;
        if (motion == glm::vec3(0.0f)) break;
        // track the earliest hit across the swept collider tests
        float fraction = 1.0f;
        glm::vec3 normal(0.0f);
        float contactOffset = 0.0f;
        for (const auto& plane : planes) {
            glm::vec3 localNormal;
            if (hitPlane(plane, start, predicted, fraction, normal)) {
                const float localOffset = 1e-5f * glm::length(plane.halfSize);
                contactOffset = localOffset;
            }
        }
        for (const auto& mesh : meshColliders) {
            const auto localFrom = mesh.transform.toLocalPoint(start);
            const auto localTo = mesh.transform.toLocalPoint(predicted);
            const auto& volume = mesh.getVolume();
            glm::vec3 localNormal;
            float meshFraction = fraction;
            if (volume.firstIntersection(localFrom, localTo, meshFraction, localNormal) &&
                !volume.contains(localFrom, false)) {
                fraction = meshFraction;
                const auto worldNormal = mesh.transform.toWorldNormalUnnormalized(localNormal);
                const float normalLength = glm::length(worldNormal);
                normal = worldNormal / normalLength;
                const auto& bounds = volume.getBounds();
                const float localOffset = 1e-5f * glm::length(bounds.max - bounds.min);
                contactOffset = localOffset / normalLength;
            }
        }

        if (normal == glm::vec3(0.0f)) break;

        std::uniform_real_distribution<float> dist(0.0f, 0.0005f);

        const auto remaining = (1.0f - fraction) * motion;
        start += fraction * motion + contactOffset * normal;
        // sweep the remaining tangential displacement against the next wall
        predicted = start + remaining - glm::dot(remaining, normal) * normal;
        predicted += dist(rng) * normal;
        if (contact + 1 == maxContacts) {
            // stop at the last contact when the remaining motion is unchecked
            predicted = start;
        }
    }

    // a small number of passes also resolves contacts at corners and overlaps.
    for (int pass = 0; pass < 3; ++pass) {
        const glm::vec3 previous = predicted;
        for (const auto& box : boxContainers) {
            const auto local = box.transform.toLocalPoint(predicted);
            const auto corrected = glm::clamp(local, -box.halfSize, box.halfSize);
            if (local != corrected) predicted = box.transform.toWorldPoint(corrected);
        }
        for (const auto& sphere : sphereContainers) {
            const auto local = sphere.transform.toLocalPoint(predicted);
            const float distanceSquared = glm::dot(local, local);
            if (distanceSquared > sphere.radius * sphere.radius) {
                predicted = sphere.transform.toWorldPoint(local * (sphere.radius / glm::sqrt(distanceSquared)));
            }
        }
        for (const auto& mesh : meshColliders) {
            const auto local = mesh.transform.toLocalPoint(predicted);
            if (mesh.getVolume().contains(local)) {
                predicted = mesh.transform.toWorldPoint(mesh.getVolume().projectOutside(local));
            }
        }
        if (predicted == previous) break;
    }
    return predicted;
}
