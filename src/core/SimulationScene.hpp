#pragma once

#include "Colliders.hpp"
#include "GeometryVolume.hpp"
#include "Particle.hpp"
#include "SimulationParams.hpp"
#include <vector>

class SimulationScene {
public:
    float getRestDensity() const;
    void setRestDensity(float density);

    void addBoxFluid(BoxVolume box);
    void addSphereFluid(SphereVolume sphere);
    void addMeshFluid(MeshVolume mesh);

    const std::vector<BoxVolume>& getBoxFluids() const;
    const std::vector<SphereVolume>& getSphereFluids() const;
    const std::vector<MeshVolume>& getMeshFluids() const;

    ColliderSet& getColliders();
    const ColliderSet& getColliders() const;

    bool initialFluidBounds(Aabb& result) const;

    std::vector<Particle> createInitialParticles(const SimulationParams& params) const;

private:
    bool insideAnyFluid(const glm::vec3& point) const;

    float restDensity = 1000.0f;
    std::vector<BoxVolume> boxFluids;
    std::vector<SphereVolume> sphereFluids;
    std::vector<MeshVolume> meshFluids;
    ColliderSet colliders;
};
