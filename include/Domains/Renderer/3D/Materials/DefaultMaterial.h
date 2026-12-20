#pragma once

#include "Math/Vector/Vector3.h"
#include "Material.h"
#include "Engine/Serialization_V2/Meta/Reflect/Reflectable.h"

namespace Renderer::R3D::Materials {
    struct DefaultMaterial : public Material, public Serialization::Meta::ReflectableT<DefaultMaterial> {
    private:
        Vector3f color;

    public:
        DefaultMaterial() : Material(MaterialType::DEFAULT) {}

        void SetColor(const Vector3f& newColor) { color = newColor; }
        Vector3f GetColor() { return color; }

        static void Reflect(Serialization::Meta::ReflectTag, Serialization::Meta::MetaClass<DefaultMaterial>& desc) {
            desc.SetName("DefaultMaterial")
                .AddField(&DefaultMaterial::color, "color");
        }
    };
}