#pragma once

#include "World/Data/Types.h"
#include "../../Core/BaseShape.h"

namespace Collisions {
    struct Polyhedron : public BaseShape {
        World::Data::DataKey hullKey;
    };
}