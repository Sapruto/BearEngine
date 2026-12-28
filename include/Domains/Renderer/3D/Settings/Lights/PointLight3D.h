#pragma once

#include "ILight3D.h"
#include "Math/Vector/Vector3.h"
#include "World/Data/Types.h"
#include "Engine/Serialization_V2/Meta/Reflect/Reflectable.h"

class Transform3D;

namespace Renderer::R3D::Lights {
    class PointLight3D : public ILight3D, public Serialization::Meta::ReflectableT<PointLight3D> {
    private:
        Vector3f color;
        float intensity;

        float radius;
        float linear;
        float quadratic;

    public:
        World::Data::DataId transformId;

        PointLight3D(float rad = 10.0f) {
            color = Vector3f(1.0f, 1.0f, 1.0f);
            intensity = 1.0f;
            radius = rad;
            linear = 2.0f / rad;
            quadratic = 1.0f / (rad * rad);
        }

        Vector3f GetColor() const { return color; }
        float GetIntensity() const { return intensity; }

        void SetColor(const Vector3f& c) { color = c; }
        void SetIntensity(float i) { intensity = i; }

        float GetRadius() const { return radius; }
        void SetRadius(float rad) {
            radius = rad;
            linear = 2.0f / rad;
            quadratic = 1.0f / (rad * rad);
        }

        float GetLinear() const { return linear; }
        float GetQuadratic() const { return quadratic; }

        LightData GetLightData() const override;

        static void Reflect(Serialization::Meta::ReflectTag, Serialization::Meta::MetaClass<PointLight3D>& desc) {
            desc.SetName("PointLight3D")
                .AddField(&PointLight3D::color, "color")
                .AddField(&PointLight3D::intensity, "intensity")
                .AddField(&PointLight3D::radius, "radius")
                .AddField(&PointLight3D::linear, "linear")
                .AddField(&PointLight3D::quadratic, "quadratic");
        }
    };
}