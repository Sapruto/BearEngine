#include "Domains/Renderer/3D/Settings/Lights/DirectionalLight3D.h"

#include <cmath>

using namespace Renderer::R3D::Lights;

DirectionalLight3D::DirectionalLight3D()  {
    direction = Vector3f(0.0f, -1.0f, 0.0f);
    shadowAreaSize = 50.0f;
    nearPlane = 1.0f;
    farPlane = 100.0f;
}

DirectionalLight3D::DirectionalLight3D(const Vector3f& dir, const Vector3f& col, float intens)  {
    direction = dir.Normalized();
    color = col;
    intensity = intens;
    shadowAreaSize = 50.0f;
    nearPlane = 1.0f;
    farPlane = 100.0f;
}

void DirectionalLight3D::SetColor(const Vector3f& col) {
    color = col.Normalized();
}

void DirectionalLight3D::SetDirection(const Vector3f& dir) {
    direction = dir.Normalized();
}

Matrix4x4f DirectionalLight3D::GetLightSpaceMatrix() const {
    Matrix4x4f lightProjection = Matrix4x4f::Ortho(
        -shadowAreaSize, shadowAreaSize,
        -shadowAreaSize, shadowAreaSize,
        nearPlane, farPlane
    );
    
    Vector3f dir = direction.Normalized();
    Vector3f lightPos = -dir * DEFAULT_LIGHT_OFFSET;
    Vector3f lightTarget = lightPos + dir;
    Vector3f up(0.0f, 1.0f, 0.0f);
    
    if (std::abs(dir.y) > DIRECTION_UP_THRESHOLD) {
        up = Vector3f(0.0f, 0.0f, 1.0f);
    }
    
    Matrix4x4f lightView = Matrix4x4f::LookAt(lightPos, lightTarget, up);
    
    return Matrix4x4f((lightProjection * lightView).GetData());
}

LightData DirectionalLight3D::GetLightData() const {
    DirectionalLightData data;
    data.direction = GetDirection();
    data.color = GetColor();
    data.intensity = GetIntensity();
    return data;
}