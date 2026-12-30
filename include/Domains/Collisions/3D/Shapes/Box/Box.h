#pragma once

#include "Math/Geometry/AABB.h"
#include "../../Core/BaseShape.h"

namespace Collisions {
    struct Box : public BaseShape {
        AABB_3D aabb{};

        Box() = default;
        Box(AABB_3D aabb_) : aabb(aabb_) {}
    };
}