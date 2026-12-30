#pragma once

#include "../Shapes/Box/Box.h"
#include "../Shapes/Box/BoxPool.h"
#include "../Shapes/Box/IntersectBoxBox.h"
#include "../Shapes/Sphere/Sphere.h"
#include "../Shapes/Sphere/SpherePool.h"
#include "../Shapes/Sphere/IntersectSphereSphere.h"
#include "../Core/ContactData.h"
#include "Domains/Transform/3D/TransformDomain3D.h"
#include "World/Data/DataContext.h"

#include <optional>
#include <cmath>

namespace Collisions {
    inline std::optional<ContactData> IntersectBoxSphere(World::Data::DataKey keyBox, World::Data::DataKey keySphere) {
        auto& dataContext = World::Data::DataContext::Get();

        auto* boxPool = dataContext.GetPool<BoxPool>(keyBox.poolId);
        auto* spherePool = dataContext.GetPool<SpherePool>(keySphere.poolId);
        if (!boxPool || !spherePool) {
            return std::nullopt;
        }

        const Box* box = boxPool->Get(keyBox);
        const Sphere* sphere = spherePool->Get(keySphere);
        if (!box || !sphere) {
            return std::nullopt;
        }

        auto* tfDomain = dataContext.GetPool<Transform::TransformDomain3D>(box->transformKey.poolId);
        if (!tfDomain) {
            return std::nullopt;
        }

        const Detail::OBB obb = Detail::BuildOBB(*box, *tfDomain);
        const Detail::WorldSphere ws = Detail::BuildWorldSphere(*sphere, *tfDomain);

        const Vector3f relCenter = ws.center - obb.center;
        const float localCenter[3] = {
            relCenter.Dot(obb.axes[0]),
            relCenter.Dot(obb.axes[1]),
            relCenter.Dot(obb.axes[2])
        };

        float clamped[3];
        bool isInside = true;
        for (int i = 0; i < 3; i++) {
            if (localCenter[i] > obb.extents[i]) {
                clamped[i] = obb.extents[i];
                isInside = false;
            }
            else if (localCenter[i] < -obb.extents[i]) {
                clamped[i] = -obb.extents[i];
                isInside = false;
            }
            else {
                clamped[i] = localCenter[i];
            }
        }

        Vector3f normal = Vector3f::Zero();
        Vector3f worldPointOnBox = Vector3f::Zero();
        float penetration = 0.0f;

        if (!isInside) {
            worldPointOnBox = obb.center + obb.axes[0] * clamped[0] + obb.axes[1] * clamped[1] + obb.axes[2] * clamped[2];
            const Vector3f boxToSphere = ws.center - worldPointOnBox;
            const float distSq = boxToSphere.Dot(boxToSphere);

            if (distSq > ws.radius * ws.radius) {
                return std::nullopt;
            }

            const float dist = std::sqrt(distSq);
            normal = (dist > 1e-6f) ? (boxToSphere * (1.0f / dist)) : obb.axes[1];
            penetration = ws.radius - dist;
        }
        else {
            int minAxis = 0;
            float minFaceDist = obb.extents[0] - std::fabs(localCenter[0]);

            for (int i = 1; i < 3; i++) {
                const float faceDist = obb.extents[i] - std::fabs(localCenter[i]);
                if (faceDist < minFaceDist) {
                    minFaceDist = faceDist;
                    minAxis = i;
                }
            }

            const float sign = (localCenter[minAxis] >= 0.0f) ? 1.0f : -1.0f;
            normal = obb.axes[minAxis] * sign;

            clamped[minAxis] = obb.extents[minAxis] * sign;
            worldPointOnBox = obb.center + obb.axes[0] * clamped[0] + obb.axes[1] * clamped[1] + obb.axes[2] * clamped[2];
            penetration = minFaceDist + ws.radius;
        }

        ContactData contact{};
        contact.a = keyBox;
        contact.b = keySphere;
        contact.normal = normal;
        contact.points[0] = ContactPoint{
            worldPointOnBox,
            ws.center - normal * ws.radius,
            penetration
        };
        contact.pointCount = 1;

        return contact;
    }
}