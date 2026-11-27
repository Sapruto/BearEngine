#pragma once

#include "Math/Quaternion.h"
#include "Math/Vector/BaseVector.h"
#include "World/Data/DataTag.h"

namespace Transform {
    template<typename VectorT>
        requires (std::is_base_of_v<Vector, VectorT>)
    class ITransform : public World::Data::DataTag {
    public:
        virtual ~ITransform() = default;

        virtual VectorT GetGlobalPosition() const = 0;
        virtual VectorT GetGlobalScale() const = 0;
        virtual Quaternionf GetGlobalRotation() const = 0;

        virtual const VectorT& GetLocalPosition() const = 0;
        virtual const VectorT& GetLocalScale() const = 0;
        virtual const Quaternionf& GetLocalRotation() const = 0;

        virtual void SetLocalPosition(const VectorT& p) = 0;
        virtual void SetLocalScale(const VectorT& s) = 0;
        virtual void SetLocalRotation(const Quaternionf& r) = 0;

        virtual void SetGlobalPositionAsLocal(const VectorT& p, bool considerParents = false) = 0;
        virtual void SetGlobalScaleAsLocal(const VectorT& s, bool considerParents = false) = 0;
        virtual void SetGlobalRotationAsLocal(const Quaternionf& r, bool considerParents = false) = 0;
    };
}