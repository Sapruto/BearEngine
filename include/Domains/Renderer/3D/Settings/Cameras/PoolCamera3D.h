#pragma once

#include "Domains/Transform/3D/Transform3D.h"
#include "Domains/Transform/3D/TransformDomain3D.h"
#include "World/Data/DataPool.h"
#include "World/Data/DataContext.h"

#include "Math/Matrix/Matrix4x4.h"
#include "Math/Quaternion.h"

#include "Camera3D.h"

namespace Renderer::R3D {
    class PoolCamera3D : public World::Data::DataPool<Camera3D, PoolCamera3D> {
    private:
        World::Data::DataId currentCamera;

    public:
        Matrix4x4f GetViewMatrix(World::Data::DataId id) const {
            auto* camera = GetDataPtrConst(id);
            if (!camera) return Matrix4x4f::Identity();

            auto* transformDomain = World::Data::DataContext::Get().GetPool<Transform::TransformDomain3D>(camera->transformKey.poolId);
            if (!transformDomain) return Matrix4x4f::Identity();

            const Vector3f& pos = transformDomain->GetGlobalPosition(camera->transformKey.dataId);
            const Quaternionf& rot = transformDomain->GetGlobalRotation(camera->transformKey.dataId);
            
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

            auto* transformDomain = World::Data::DataContext::Get().GetPool<Transform::TransformDomain3D>(camera->transformKey.poolId);
            if (!transformDomain) return Vector3f::Zero();
            
            return transformDomain->GetGlobalPosition(camera->transformKey.dataId);
        }

        void SetCurrentCamera(World::Data::DataId id) {
            if (!GetDataPtr(id)) return;
            currentCamera = id;
        }

        World::Data::DataId GetCurrentCamera() {
            return currentCamera;
        }
    };
}