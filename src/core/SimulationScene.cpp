#include "SimulationScene.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <glm/common.hpp>
#include <stdexcept>
#include <utility>

// return the rest density shared by all fluid regions
float SimulationScene::getRestDensity() const {
    return restDensity;
}

// set a valid positive rest density for the scene
void SimulationScene::setRestDensity(float density) {
    if (!std::isfinite(density) || density <= 0.0f) {
        throw std::invalid_argument("restDensity must be finite and positive");
    }
    restDensity = density;
}

// add a box-shaped region to the initial fluid
void SimulationScene::addBoxFluid(BoxVolume box) {
    boxFluids.push_back(box);
}

// add a spherical region to the initial fluid
void SimulationScene::addSphereFluid(SphereVolume sphere) {
    sphereFluids.push_back(sphere);
}

// move a mesh volume into the initial fluid regions
void SimulationScene::addMeshFluid(MeshVolume mesh) {
    meshFluids.push_back(std::move(mesh));
}

// return the collider set for scene editing
ColliderSet& SimulationScene::getColliders() {
    return colliders;
}

// return the scene collider set for read-only access
const ColliderSet& SimulationScene::getColliders() const {
    return colliders;
}

// return the initial box-shaped fluid regions
const std::vector<BoxVolume>& SimulationScene::getBoxFluids() const { return boxFluids; }
// return the initial spherical fluid regions
const std::vector<SphereVolume>& SimulationScene::getSphereFluids() const { return sphereFluids; }
// return the initial mesh-shaped fluid regions
const std::vector<MeshVolume>& SimulationScene::getMeshFluids() const { return meshFluids; }

// merge the bounds of all initial fluid regions
bool SimulationScene::initialFluidBounds(Aabb& result) const {
    bool found = false;
    const auto include = [&](const Aabb& bounds) {
        if (found) {
            result.min = glm::min(result.min, bounds.min);
            result.max = glm::max(result.max, bounds.max);
        } else {
            result = bounds;
            found = true;
        }
    };

    for (const auto& box : boxFluids) include(getBounds(box));
    for (const auto& sphere : sphereFluids) include(getBounds(sphere));
    for (const auto& mesh : meshFluids) include(mesh.getBounds());
    return found;
}

// check whether at least one initial fluid region contains the point
bool SimulationScene::insideAnyFluid(const glm::vec3& point) const {
    for (const auto& box : boxFluids) {
        if (contains(box, point)) return true;
    }
    for (const auto& sphere : sphereFluids) {
        if (contains(sphere, point)) return true;
    }
    for (const auto& mesh : meshFluids) {
        if (mesh.contains(point)) return true;
    }
    return false;
}

// sample the combined initial fluid and reject points blocked by colliders
std::vector<Particle> SimulationScene::createInitialParticles(const SimulationParams& params) const {
    Aabb bounds;
    if (!initialFluidBounds(bounds)) return {};

    if (params.particleSamplingMode == ParticleSamplingMode::BySpacing) {
        const float s = params.particleSpacing;
        if (!std::isfinite(s) || s <= 0.0f) {
            throw std::invalid_argument("particleSpacing must be finite and positive");
        }

        const glm::dvec3 counts = glm::ceil(
            (glm::dvec3(bounds.max) - glm::dvec3(bounds.min)) / static_cast<double>(s));
        for (int axis = 0; axis < 3; ++axis) {
            if (!(counts[axis] >= 0.0 && counts[axis] <= std::numeric_limits<int>::max())) {
                throw std::invalid_argument("Invalid fluid sampling bounds");
            }
        }
        const glm::ivec3 count(counts);
        const float mass = restDensity * s * s * s;
        std::vector<Particle> particles;

        // visit each grid cell once, even where fluid regions overlap
        for (int z = 0; z < count.z; ++z) {
            for (int y = 0; y < count.y; ++y) {
                for (int x = 0; x < count.x; ++x) {
                    const glm::vec3 point =
                        bounds.min + s * (glm::vec3(x, y, z) + 0.5f);

                    if (insideAnyFluid(point) && colliders.allowsPosition(point)) {
                        particles.push_back({mass, point, glm::vec3(0.0f)});
                    }
                }
            }
        }

        return particles;
    }
    if (params.particleSamplingMode == ParticleSamplingMode::ByCount) {
        std::size_t targetCount = params.particleCount;
        // use a fixed sample count to estimate the accepted fluid volume
        constexpr std::size_t volumeSamples = 10'000;
        constexpr std::size_t attemptsPerParticle = 100;

        if (targetCount == 0 ||
            targetCount > std::numeric_limits<std::size_t>::max() / attemptsPerParticle) {
            throw std::invalid_argument("Invalid particleCount");
        }

        const glm::vec3 extent = bounds.max - bounds.min;
        if (extent.x <= 0.0f || extent.y <= 0.0f || extent.z <= 0.0f) {
            throw std::runtime_error("Fluid bounds have no volume");
        }

        std::mt19937 rng(42);
        std::uniform_real_distribution<float> unit(0.0f, 1.0f);

        const auto maxAttempts = std::max(
            volumeSamples, targetCount * attemptsPerParticle);

        std::size_t volumeHits = 0;
        std::vector<Particle> particles;
        particles.reserve(targetCount);

        for (std::size_t i = 0; i < maxAttempts; ++i) {
            const glm::vec3 t{unit(rng), unit(rng), unit(rng)};
            const glm::vec3 point = bounds.min + t * extent;

            if (insideAnyFluid(point) && colliders.allowsPosition(point)) {
                if (i < volumeSamples) {
                    ++volumeHits;
                }
                if (particles.size() < targetCount) {
                    particles.push_back({0.0f, point, glm::vec3(0.0f)});
                }
            }

            if (i + 1 >= volumeSamples && particles.size() == targetCount) {
                break;
            }
        }

        if (particles.size() != targetCount || volumeHits == 0) {
            throw std::runtime_error("Could not sample enough points in the fluid");
        }

        const double boxVolume = double(extent.x) * extent.y * extent.z;
        const double fluidVolume = boxVolume * double(volumeHits) / volumeSamples;
        const float mass = static_cast<float>(restDensity * fluidVolume / targetCount);

        for (auto& particle : particles) {
            particle.mass = mass;
        }

        return particles;
    }

    return {};
}
