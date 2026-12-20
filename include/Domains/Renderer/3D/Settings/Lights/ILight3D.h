#pragma once

#include "LightDataVariant.h"

namespace Renderer::R3D::Lights {
    class ILight3D {
    public:
        ILight3D() = default;
        virtual ~ILight3D() = default;
        
        virtual LightData GetLightData() const = 0;
    };
}