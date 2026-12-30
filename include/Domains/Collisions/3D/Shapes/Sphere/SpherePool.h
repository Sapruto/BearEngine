#pragma once

#include "Domains/Transform/3D/TransformDomain3D.h"
#include "../../Core/ShapeRegistry.h"
#include "Details.h"
#include "Sphere.h"

namespace Collisions {
    inline AABB_3D ComputeSphereAABB(const Sphere& sphere) {
        auto& dataContext = World::Data::DataContext::Get();
        auto* tfDomain = dataContext.GetPool<Transform::TransformDomain3D>(sphere.transformKey.poolId);
        if (!tfDomain) {
            return AABB_3D{};
        }

        const Detail::WorldSphere ws = Detail::BuildWorldSphere(sphere, *tfDomain);
        const Vector3f extent(ws.radius, ws.radius, ws.radius);

        return AABB_3D{ ws.center - extent, ws.center + extent };
    }

    class SpherePool : public TypedShapePool<Sphere, SpherePool> {
    protected:
        AABB_3D ComputeShapeAABB(const Sphere& shape) const override {
            return ComputeSphereAABB(shape);
        }
    };
}