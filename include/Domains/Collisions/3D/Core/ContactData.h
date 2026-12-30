#pragma once

#include "World/Data/Types.h"
#include "Math/Vector/Vector3.h"

namespace Collisions {
    struct ContactPoint {
        Vector3f worldPointA;
        Vector3f worldPointB;
        float penetaration;
    };

    struct ContactData {
        World::Data::DataKey a;
        World::Data::DataKey b;
        Vector3f normal; //? from shape a to shape b

        ContactPoint points[4];
        uint8_t pointCount = 0;
    };
}