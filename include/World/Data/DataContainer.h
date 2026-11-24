#pragma once

#include "Types.h"
#include "DataTag.h"

#include "../Models/ObjectModel.h"

#include <vector>

namespace World::Data {
    struct DataContainer : public DataTag, public Models::ObjectModelT<DataContainer> {
        std::vector<DataKey> dataIds;
    };
}