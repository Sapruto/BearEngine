#pragma once

#include "Engine/Serialization_V2/Meta/Classes/Class.h"
#include "Engine/Serialization_V2/Meta/Reflect/Reflectable.h"
#include "Engine/Serialization_V2/Meta/Reflect/ReflectableConcept.h"
#include "ILight3D.h"
#include "Math/Matrix/Matrix4x4.h"
#include "Math/Vector/Vector3.h"

namespace Renderer::R3D::Lights {
    class DirectionalLight3D : public ILight3D, public Serialization::Meta::ReflectableT<DirectionalLight3D> {
    private:
        Vector3f direction;
        Vector3f color;
        float intensity;
        float shadowAreaSize;
        float nearPlane;
        float farPlane;

        static constexpr float DEFAULT_LIGHT_OFFSET = 50.0f;
        static constexpr float DIRECTION_UP_THRESHOLD = 0.99f;

    public:
        DirectionalLight3D();
        DirectionalLight3D(const Vector3f& dir, const Vector3f& col, float intens);
        
        void SetColor(const Vector3f& col);
        void SetDirection(const Vector3f& dir);
        void SetIntensity(float intens) { intensity = intens; }
        
        float GetShadowArea() const { return shadowAreaSize; }
        void SetShadowArea(float size) { shadowAreaSize = size; }
        
        Vector3f GetDirection() const { return direction; }
        Vector3f GetColor() const { return color; }
        float GetNearPlane() const { return nearPlane; }
        float GetFarPlane() const { return farPlane; }
        float GetIntensity() const { return intensity; }
        void SetShadowPlanes(float nearP, float farP) {
            nearPlane = nearP;
            farPlane = farP;
        }
        
        Matrix4x4f GetLightSpaceMatrix() const;
        LightData GetLightData() const override;

        static void Reflect(Serialization::Meta::ReflectTag, Serialization::Meta::MetaClass<DirectionalLight3D>& desc) {
            desc.SetName("DirectionalLight3D")
                .AddField(&DirectionalLight3D::direction, "direction")
                .AddField(&DirectionalLight3D::color, "color")
                .AddField(&DirectionalLight3D::intensity, "intensity")
                .AddField(&DirectionalLight3D::shadowAreaSize, "shadowAreaSize")
                .AddField(&DirectionalLight3D::nearPlane, "nearPlane")
                .AddField(&DirectionalLight3D::farPlane, "farPlane");
        }
    };
}