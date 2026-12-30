#pragma once

#include "Domains/Transform/3D/TransformDomain3D.h"
#include "Polyhedron.h"
#include "ConvexHullPool.h"
#include "../../Core/ShapeRegistry.h"

#include <cmath>

namespace Collisions {
    inline AABB_3D ComputePolyhedronAABB(const Polyhedron& poly) {
        auto& dataContext = World::Data::DataContext::Get();

        auto* hullPool = dataContext.GetPool<ConvexHullPool>(poly.hullKey.poolId);
        if (!hullPool) {
            return AABB_3D{};
        }

        const ConvexHull* hull = hullPool->Get(poly.hullKey);
        if (!hull) {
            return AABB_3D{};
        }

        auto* tfDomain = dataContext.GetPool<Transform::TransformDomain3D>(poly.transformKey.poolId);
        if (!tfDomain) {
            return AABB_3D{};
        }

        const World::Data::DataId tfId = poly.transformKey.dataId;
        const Vector3f pos = tfDomain->GetGlobalPosition(tfId);
        const Quaternionf rot = tfDomain->GetGlobalRotation(tfId);
        const Vector3f scale = tfDomain->GetGlobalScale(tfId);

        const Vector3f localCenter = (hull->localAABB.min + hull->localAABB.max) * 0.5f;
        const Vector3f localHalfExtents = (hull->localAABB.max - hull->localAABB.min) * 0.5f;

        const Vector3f scaledLocalCenter(
            localCenter.x * scale.x,
            localCenter.y * scale.y,
            localCenter.z * scale.z
        );

        const Vector3f center = pos + rot.RotateVector(scaledLocalCenter);
        const Vector3f axisX = rot.RotateVector(Vector3f(1.0f, 0.0f, 0.0f)).Normalized();
        const Vector3f axisY = rot.RotateVector(Vector3f(0.0f, 1.0f, 0.0f)).Normalized();
        const Vector3f axisZ = rot.RotateVector(Vector3f(0.0f, 0.0f, 1.0f)).Normalized();

        const float extX = localHalfExtents.x * std::fabs(scale.x);
        const float extY = localHalfExtents.y * std::fabs(scale.y);
        const float extZ = localHalfExtents.z * std::fabs(scale.z);

        const Vector3f worldHalfExtents(
            std::fabs(axisX.x) * extX + std::fabs(axisY.x) * extY + std::fabs(axisZ.x) * extZ,
            std::fabs(axisX.y) * extX + std::fabs(axisY.y) * extY + std::fabs(axisZ.y) * extZ,
            std::fabs(axisX.z) * extX + std::fabs(axisY.z) * extY + std::fabs(axisZ.z) * extZ
        );

        return AABB_3D{ center - worldHalfExtents, center + worldHalfExtents };
    }

    class PolyhedronPool final : public TypedShapePool<Polyhedron, PolyhedronPool> {
    protected:
        AABB_3D ComputeShapeAABB(const Polyhedron& poly) const override {
            return ComputePolyhedronAABB(poly);
        }
    };
}