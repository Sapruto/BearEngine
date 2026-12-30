#pragma once

#include "Math/Geometry/AABB.h"
#include "World/Data/Types.h"

#include <span>

namespace Collisions {
    struct BroadphaseEntry {
        World::Data::DataKey shapeKey;
        AABB_3D aabb;

        bool operator==(const BroadphaseEntry&) const = default;
    };

    struct BroadphasePair {
        World::Data::DataKey a;
        World::Data::DataKey b;

        bool operator==(const BroadphasePair&) const = default;
    };

    class IBroadphase {
    public:
        virtual ~IBroadphase() = default;

        virtual void Update(std::span<const BroadphaseEntry> entries) = 0;
        virtual std::span<const BroadphasePair> ComputePairs() = 0;
    };
}