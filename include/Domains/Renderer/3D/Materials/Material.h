#pragma once

#include "MaterialType.h"

namespace Renderer::R3D::Materials {
    class Material {
    private:
        MaterialType type;

    public:
        explicit Material(MaterialType newType) : type(newType) {}
        virtual ~Material() = default;

        MaterialType GetType() { return type; }
    };
}