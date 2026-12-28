#pragma once

#include "General/TypeGeneration/TypeId.h"
#include "Math/Geometry/AABB.h"
#include "Math/Vector/BaseVector.h"
#include "World/Data/DataTag.h"

#include <cstdint>
#include <type_traits>

namespace Collisions {
    using ShapeType = uint64_t;

    template<typename VectorT>
        requires (std::is_base_of_v<Vector, VectorT>)
    struct IShape : public World::Data::DataTag {
        AABB<VectorT> aabb;
    };

    template<typename Derived, typename VectorT>
    struct TypedShape : public IShape<VectorT> {
        static inline const ShapeType typeId = General::Typing::GetTypeId<Derived>();

        TypedShape() {
            static_assert(std::is_base_of_v<TypedShape<Derived, VectorT>, Derived>,
                        "Derived must inherit from TypedShape");
        }
    };
}