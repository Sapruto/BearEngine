#pragma once

#include "Math/Quaternion.h"
#include "Math/Vector/BaseVector.h"
#include "World/Data/DataTag.h"

namespace Transform {
    template<typename VectorT>
        requires (std::is_base_of_v<Vector, VectorT>)
    class ITransform : public World::Data::DataTag {
    public:
        VectorT position;
        VectorT scale;
        Quaternionf rotation;
    };
}