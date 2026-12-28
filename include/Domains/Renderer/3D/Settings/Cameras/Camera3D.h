#pragma once

#include "Math/Matrix/Matrix4x4.h"
#include "Math/Vector/Vector3.h"

#include "World/Data/Types.h"
#include "World/Data/DataTag.h"

class Transform3D;

namespace Renderer::R3D {
    struct Camera3D : public World::Data::DataTag {
        World::Data::DataKey transformKey{};
    };
}