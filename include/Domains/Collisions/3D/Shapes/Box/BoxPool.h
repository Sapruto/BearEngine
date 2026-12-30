#pragma once

#include "Details.h"
#include "Box.h"
#include "../../Core/ShapeRegistry.h"

#include "Domains/Transform/3D/TransformDomain3D.h"

namespace Collisions {
    inline AABB_3D ComputeBoxAABB(const Box& box) {
        auto& dataContext = World::Data::DataContext::Get();
        auto* tfDomain = dataContext.GetPool<Transform::TransformDomain3D>(box.transformKey.poolId);
        if (!tfDomain) return AABB_3D{};

        const Detail::OBB obb = Detail::BuildOBB(box, *tfDomain);

        const Vector3f worldHalfExtents(
            std::fabs(obb.axes[0].x) * obb.extents[0] + std::fabs(obb.axes[1].x) * obb.extents[1] + std::fabs(obb.axes[2].x) * obb.extents[2],
            std::fabs(obb.axes[0].y) * obb.extents[0] + std::fabs(obb.axes[1].y) * obb.extents[1] + std::fabs(obb.axes[2].y) * obb.extents[2],
            std::fabs(obb.axes[0].z) * obb.extents[0] + std::fabs(obb.axes[1].z) * obb.extents[1] + std::fabs(obb.axes[2].z) * obb.extents[2]
        );

        return AABB_3D{ obb.center - worldHalfExtents, obb.center + worldHalfExtents };
    }

    class BoxPool : public TypedShapePool<Box, BoxPool> {
    protected:
        AABB_3D ComputeShapeAABB(const Box& shape) const override {
            return ComputeBoxAABB(shape);
        }
    };
}