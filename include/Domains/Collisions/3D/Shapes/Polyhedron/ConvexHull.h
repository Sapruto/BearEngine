#pragma once

#include "World/Data/DataTag.h"
#include "Math/Vector/Vector3.h"
#include "Math/Geometry/AABB.h"

#include <vector>
#include <utility>
#include <algorithm>
#include <limits>

namespace Collisions {
    struct ConvexHull : public World::Data::DataTag {
        std::vector<Vector3f> vertices;
        std::vector<std::pair<unsigned int, unsigned int>> communications;
        AABB_3D localAABB{};

        void RecalculateAABB() {
            if (vertices.empty()) {
                localAABB = AABB_3D{};
                return;
            }

            Vector3f minPt(
                std::numeric_limits<float>::max(),
                std::numeric_limits<float>::max(),
                std::numeric_limits<float>::max()
            );
            Vector3f maxPt(
                std::numeric_limits<float>::lowest(),
                std::numeric_limits<float>::lowest(),
                std::numeric_limits<float>::lowest()
            );

            for (const auto& v : vertices) {
                minPt.x = std::min(minPt.x, v.x);
                minPt.y = std::min(minPt.y, v.y);
                minPt.z = std::min(minPt.z, v.z);

                maxPt.x = std::max(maxPt.x, v.x);
                maxPt.y = std::max(maxPt.y, v.y);
                maxPt.z = std::max(maxPt.z, v.z);
            }

            localAABB = AABB_3D{ minPt, maxPt };
        }
    };
}