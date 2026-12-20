#pragma once

#include "Domains/Transform/3D/Transform3D.h"
#include "Domains/Transform/3D/TransformDomain3D.h"
#include "World/Data/DataPool.h"

#include "Math/Matrix/Matrix4x4.h"
#include "Math/Quaternion.h"

#include "Camera3D.h"

namespace Renderer::R3D {
    class PoolCamera3D : public World::Data::DataPool<Camera3D> {
    private:
        Transform::TransformDomain3D* domain;

        World::Data::DataId currentCamera;

    public:
        Matrix4x4f GetViewMatrix(World::Data::DataId id) const {
            if (!domain) return Matrix4x4f::Identity();

            auto* camera = GetDataPtrConst(id);
            if (!camera) return Matrix4x4f::Identity();
            
            const Vector3f& pos = domain->GetGlobalPosition(camera->transformId);
            const Quaternionf& rot = domain->GetGlobalRotation(camera->transformId);
            
            Vector3f front = rot.RotateVector(Vector3f(0, 0, -1));
            Vector3f up = rot.RotateVector(Vector3f(0, 1, 0));
            
            Vector3f target = pos + front;
            
            return Matrix4x4f::LookAt(pos, target, up);
        }

        Matrix4x4f GetProjectionMatrix(float aspectRatio) const {
            return Matrix4x4f::Perspective(45.0f, aspectRatio, 0.1f, 100.0f);
        }

        Vector3f GetCameraPosition(World::Data::DataId id) const {
            auto* camera = GetDataPtrConst(id);
            if (!camera) return Vector3f::Zero();
            return domain->GetGlobalPosition(camera->transformId);
        }

        void SetCurrentCamera(World::Data::DataId id) {
            if (!GetDataPtr(id)) return;
            currentCamera = id;
        }

        World::Data::DataId GetCurrentCamera() {
            return currentCamera;
        }

        void SetTransformDomain(Transform::TransformDomain3D* domain_) { domain = domain_; }
        Transform::TransformDomain3D* GetTransformDomain() { return domain; }
    };
}