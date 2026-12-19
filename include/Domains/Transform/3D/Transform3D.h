#pragma once

#include "../Core/Transform.h"

#include "Engine/Serialization_V2/Meta/Classes/Class.h"
#include "Engine/Serialization_V2/Meta/Reflect/Reflectable.h"
#include "Engine/Serialization_V2/Meta/Reflect/ReflectableConcept.h"
#include "Math/Vector/Vector3.h"

#include <cmath>

namespace Transform {
    class TransformDomain3D;

    struct Transform3D : public ITransform<Vector3f>, public Serialization::Meta::ReflectableT<Transform3D> {
        static void Reflect(Serialization::Meta::ReflectTag, Serialization::Meta::MetaClass<Transform3D>& desc) {
            desc.SetName("Transform3D")
                .AddField(&Transform3D::position, "position")
                .AddField(&Transform3D::rotation, "rotation")
                .AddField(&Transform3D::scale, "scale");
        }
    };
}