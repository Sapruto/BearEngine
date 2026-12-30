#pragma once

#include "World/Data/DataTag.h"
#include "World/Data/Types.h"

namespace Collisions {
    struct BaseShape : public World::Data::DataTag {
        World::Data::DataKey transformKey;
    };
}