#pragma once

#include "Sphere.h"
#include "Domains/Transform/3D/TransformDomain3D.h"

#include <cmath>
#include <algorithm>

namespace Collisions {
    namespace Detail {
        struct WorldSphere {
            Vector3f center;
            float radius;
        };

        inline WorldSphere BuildWorldSphere(const Sphere& sphere, const Transform::TransformDomain3D& tfDomain) {
            const World::Data::DataId tfId = sphere.transformKey.dataId;

            const Vector3f pos = tfDomain.GetGlobalPosition(tfId);
            const Quaternionf rot = tfDomain.GetGlobalRotation(tfId);
            const Vector3f scale = tfDomain.GetGlobalScale(tfId);

            const Vector3f scaledLocalOffset(
                sphere.point.x * scale.x,
                sphere.point.y * scale.y,
                sphere.point.z * scale.z
            );

            const float maxScale = std::max({ std::fabs(scale.x), std::fabs(scale.y), std::fabs(scale.z) });

            WorldSphere ws;
            ws.center = pos + rot.RotateVector(scaledLocalOffset);
            ws.radius = sphere.radius * maxScale;
            return ws;
        }
    }
}