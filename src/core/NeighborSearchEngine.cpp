#include "NeighborSearchEngine.hpp"

#include <algorithm>
#include <array>
#include <glm/geometric.hpp>
#include <set>
#include <stdexcept>

NeighborSearchEngine::NeighborSearchEngine(float radius)
    : searchRadius(radius) {
}

// initialize brute-force search with the shared search radius
NeighborSearchEngineBruteForce::NeighborSearchEngineBruteForce(float radius)
    : NeighborSearchEngine(radius) {
}

// check each particle pair once
void NeighborSearchEngineBruteForce::runSearch(const std::vector<glm::vec3>& positions) {
    // clean history
    neighbors_list.resize(positions.size());
    for (auto& neighbors : neighbors_list) {
        neighbors.clear();
    }

    // force search
    const float radiusSquared = searchRadius * searchRadius;
    for (std::size_t i = 0; i < positions.size(); ++i) {
        for (std::size_t j = i + 1; j < positions.size(); ++j) {
            const glm::vec3 delta = positions[i] - positions[j];
            if (glm::dot(delta, delta) < radiusSquared) {
                neighbors_list[i].push_back(j);
                neighbors_list[j].push_back(i);
            }
        }
    }
}

const std::vector<std::size_t>& NeighborSearchEngine::getNeighbors(std::size_t particleIndex) const {
    return neighbors_list[particleIndex];
}



// Hash Grid Search Engine
NeighborSearchEngineHashGrid::NeighborSearchEngineHashGrid(float radius, std::size_t numParticles)
    : NeighborSearchEngine(radius),
    numParticles(numParticles),
    numBuckets(numParticles * 2 + 1),
    particleHashCoords(numParticles, 0),
    sortedParticelIndexes(numParticles,0),
    sortedParticelHashs(numParticles, 0),
    bucketStarts(numBuckets, 0),
    histogramBuckets(numBuckets, 0) {
}

// mapping particles position to (0 - numParticles-1)
void NeighborSearchEngineHashGrid::calculateHashCoord(const std::vector<glm::vec3>& positions) {
    const auto particleCount = static_cast<std::ptrdiff_t>(numParticles);
#ifdef _OPENMP
    #pragma omp parallel for schedule(static) if(particleCount >= 512)
#endif
    for (std::ptrdiff_t i = 0; i < particleCount; ++i) {
        std::tuple<int, int, int> cellCoord = positionToCellCoord(positions[i]);
        std::size_t hash = cellCoordToHash(std::get<0>(cellCoord), std::get<1>(cellCoord), std::get<2>(cellCoord));
        particleHashCoords[i] = hash;
    }
}

// mapping position to cell coord
std::tuple<int, int, int> NeighborSearchEngineHashGrid::positionToCellCoord(const glm::vec3& position) {
    const int i = std::floor(position.x / searchRadius);
    const int j = std::floor(position.y / searchRadius);
    const int k = std::floor(position.z / searchRadius);
    return std::tuple<int, int, int> {i, j, k};
}

// mapping cell coord to (0 - numParticles-1)
std::size_t NeighborSearchEngineHashGrid::cellCoordToHash(int i, int j, int k) {
    constexpr uint32_t p1 = 73856093u;
    constexpr uint32_t p2 = 19349663u;
    constexpr uint32_t p3 = 83492791u;
    std::size_t h = (i * p1) ^ (j * p2) ^ (k * p3);
    return h % numBuckets;
}

// sort particles index by bucket number
void NeighborSearchEngineHashGrid::sortIndex() {
    std::vector<HashIndexPair> pairs(numParticles);
    const auto particleCount = static_cast<std::ptrdiff_t>(numParticles);
#ifdef _OPENMP
    #pragma omp parallel for schedule(static) if(particleCount >= 512)
#endif
    for (std::ptrdiff_t i = 0; i < particleCount; ++i) {
        pairs[i] = HashIndexPair{static_cast<std::size_t>(i), particleHashCoords[i]};
    }
    std::sort(pairs.begin(), pairs.end(), [](const HashIndexPair& a, const HashIndexPair& b) {
        return a.hash < b.hash;
    });
    for (std::size_t i = 0; i < numParticles; ++i) {
        sortedParticelIndexes[i] = pairs[i].index;
        sortedParticelHashs[i] = pairs[i].hash;
        histogramBuckets[pairs[i].hash] += 1;
    }
}

// calculate start and end for each buckets
void NeighborSearchEngineHashGrid::calculateStartAndEnd() {
    std::size_t currentStart = 0;
    for (std::size_t i = 0; i < numBuckets; i++) {
        bucketStarts[i] = currentStart;
        currentStart += histogramBuckets[i];
    }
}


// put particles into hash grid
void NeighborSearchEngineHashGrid::buildHashGrid(const std::vector<glm::vec3>& positions) {
    if (positions.size() != numParticles) {
        throw std::runtime_error("NeighborSearchEngine::buildHashGrid: input positions not equal num particles");
    }

    // clean history
    particleHashCoords.assign(numParticles, 0),
    sortedParticelIndexes.assign(numParticles,0),
    sortedParticelHashs.assign(numParticles, 0),
    bucketStarts.assign(numBuckets, 0);
    histogramBuckets.assign(numBuckets, 0);

    // calculate for each particles their hash coord, which bucket belongs to
    calculateHashCoord(positions);
    // sort particles index by bucket number
    sortIndex();
    // start and ends for each buckets
    calculateStartAndEnd();
}

void NeighborSearchEngineHashGrid::runSearch(const std::vector<glm::vec3> &positions) {
    buildHashGrid(positions);

    // clean history
    neighbors_list.resize(positions.size());
    for (auto& neighbors : neighbors_list) {
        neighbors.clear();
    }

    // for every particles
    const auto particleCount = static_cast<std::ptrdiff_t>(numParticles);
#ifdef _OPENMP
    #pragma omp parallel for schedule(static) if(particleCount >= 512)
#endif
    for (std::ptrdiff_t index = 0; index < particleCount; ++index) {
        const auto p = static_cast<std::size_t>(index);
        std::tuple<int, int, int> cellCoord = positionToCellCoord(positions[p]);
        auto& particle = positions[p];
        std::array<std::size_t, 27> visitedBuckets;
        auto visitedEnd = visitedBuckets.begin();

        // search cell neighbors: 27 cell
        for (int i = -1; i <= 1; i++) {
            for (int j = -1; j <= 1; j++) {
                for (int k = -1; k <= 1; k++) {

                    int x = std::get<0>(cellCoord);
                    int y = std::get<1>(cellCoord);
                    int z = std::get<2>(cellCoord);

                    std::size_t neighborCellHash = cellCoordToHash(x + i, y + j, z + k);
                    const auto count = histogramBuckets[neighborCellHash];
                    if (count == 0) continue;

                    if (std::find(visitedBuckets.begin(), visitedEnd, neighborCellHash)
                        != visitedEnd) {
                        continue;
                        }
                    *visitedEnd = neighborCellHash;
                    ++visitedEnd;

                    for (std::size_t n = 0; n < histogramBuckets[neighborCellHash]; n++) {
                        std::size_t bucketStart = bucketStarts[neighborCellHash];
                        std::size_t neighborsIndex = sortedParticelIndexes[bucketStart + n];

                        if (neighborsIndex == p) continue;
                        // remove particle not in radius
                        if (glm::length(positions[neighborsIndex] - particle) < searchRadius) {
                            neighbors_list[p].push_back(neighborsIndex);
                        }
                    }
                }
            }
        }
    }
}

