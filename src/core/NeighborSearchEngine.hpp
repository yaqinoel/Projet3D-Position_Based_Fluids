#pragma once

#include <cstddef>
#include <vector>
#include <tuple>

#include <glm/vec3.hpp>

struct HashIndexPair {
    std::size_t index;
    std::size_t hash;
};

class NeighborSearchEngine {
public:
    explicit NeighborSearchEngine(float radius);
    void runSearch(const std::vector<glm::vec3>& positions);
    const std::vector<std::size_t>& getNeighbors(std::size_t particleIndex) const;

protected:
    float searchRadius;
    std::vector<std::vector<std::size_t>> neighbors_list;
};

class NeighborSearchEngineHashGrid : public NeighborSearchEngine {
public:
    explicit NeighborSearchEngineHashGrid(float radius, std::size_t numParticles);
    void runSearch(const std::vector<glm::vec3>& positions);
    void calculateHashCoord(const std::vector<glm::vec3>& positions);
    std::tuple<int, int, int>  positionToCellCoord(const glm::vec3& position);
    std::size_t cellCoordToHash(int i, int j, int k);
    void sortIndex();
    void buildHashGrid(const std::vector<glm::vec3>& positions);
    void calculateStartAndEnd();

private:
    std::size_t numParticles;
    std::size_t numBuckets;
    std::vector<std::size_t> particleHashCoords;
    std::vector<std::size_t> sortedParticelHashs;
    std::vector<std::size_t> sortedParticelIndexes;
    std::vector<std::size_t> bucketStarts;
    std::vector<std::size_t> histogramBuckets;
};
