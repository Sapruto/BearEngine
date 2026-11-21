#pragma once

#include "Types.h"
#include "DataTag.h"

#include <vector>

namespace World::Objects::Data {
    struct DataContainer : public DataTag {
        std::vector<DataKey> dataIds;
    };
}