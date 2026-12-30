#pragma once

#include "../Core/IBroadphase.h"

#include "Math/Geometry/AABB.h"
#include "Math/Vector/Vector3.h"

#include <vector>
#include <span>
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include <cstdint>

namespace Collisions {
    class SpatialGridBroadphase final : public IBroadphase {
    private:
        struct Cell {
            Vector3i coords;
            std::vector<BroadphaseEntry> entries;
        };

        Vector3i WorldToCell(const Vector3f& pos) const {
            return Vector3i(
                static_cast<int>(std::floor(pos.x / cellScale)),
                static_cast<int>(std::floor(pos.y / cellScale)),
                static_cast<int>(std::floor(pos.z / cellScale))
            );
        }

        static uint64_t HashCell(int x, int y, int z) {
            constexpr uint64_t p1 = 73856093ULL;
            constexpr uint64_t p2 = 19349663ULL;
            constexpr uint64_t p3 = 83492791ULL;
            return (static_cast<uint64_t>(x) * p1) ^
                   (static_cast<uint64_t>(y) * p2) ^
                   (static_cast<uint64_t>(z) * p3);
        }

        static bool TryGetOverlapAABB(const AABB_3D& a, const AABB_3D& b, AABB_3D& outOverlap) {
            outOverlap.min.x = std::max(a.min.x, b.min.x);
            outOverlap.min.y = std::max(a.min.y, b.min.y);
            outOverlap.min.z = std::max(a.min.z, b.min.z);

            outOverlap.max.x = std::min(a.max.x, b.max.x);
            outOverlap.max.y = std::min(a.max.y, b.max.y);
            outOverlap.max.z = std::min(a.max.z, b.max.z);

            return (outOverlap.min.x <= outOverlap.max.x) &&
                    (outOverlap.min.y <= outOverlap.max.y) &&
                    (outOverlap.min.z <= outOverlap.max.z);
        }

        float cellScale;
        std::unordered_map<uint64_t, Cell> grid;
        std::vector<BroadphasePair> pairs;

    public:
        explicit SpatialGridBroadphase(float cellScale = 2.0f)
            : cellScale(cellScale) {}

        void SetCellScale(float scale) { cellScale = scale; }
        float GetCellScale() const { return cellScale; }

        void Update(std::span<const BroadphaseEntry> entries) override {
            for (auto& [hash, cell] : grid) {
                cell.entries.clear();
            }

            for (const auto& entry : entries) {
                Vector3i min = WorldToCell(entry.aabb.min);
                Vector3i max = WorldToCell(entry.aabb.max);

                for (int x = min.x; x <= max.x; x++) {
                    for (int y = min.y; y <= max.y; y++) {
                        for (int z = min.z; z <= max.z; z++) {
                            uint64_t hash = HashCell(x, y, z);
                            auto& cell = grid[hash];
                            cell.coords = Vector3i(x, y, z);
                            cell.entries.push_back(entry);
                        }
                    }
                }
            }
        }

        std::span<const BroadphasePair> ComputePairs() override {
            pairs.clear();

            for (const auto& [hash, cell] : grid) {
                const auto& cellEntries = cell.entries;
                const size_t count = cellEntries.size();
                if (count < 2) {
                    continue;
                }

                for (size_t i = 0; i < count; i++) {
                    for (size_t j = i + 1; j < count; j++) {
                        const auto& a = cellEntries[i];
                        const auto& b = cellEntries[j];

                        AABB_3D overlap;
                        if (!TryGetOverlapAABB(a.aabb, b.aabb, overlap)) {
                            continue;
                        }

                        if (WorldToCell(overlap.min) != cell.coords) {
                            continue;
                        }

                        if (a.shapeKey < b.shapeKey) {
                            pairs.push_back({ a.shapeKey, b.shapeKey });
                        }
                        else {
                            pairs.push_back({ b.shapeKey, a.shapeKey });
                        }
                    }
                }
            }

            return pairs;
        }
    };
}