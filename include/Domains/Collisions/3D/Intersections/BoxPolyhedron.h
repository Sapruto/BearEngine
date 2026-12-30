#pragma once

#include "../Shapes/Box/Box.h"
#include "../Shapes/Box/BoxPool.h"
#include "../Shapes/Box/IntersectBoxBox.h"
#include "../Shapes/Polyhedron/Polyhedron.h"
#include "../Shapes/Polyhedron/PolyhedronPool.h"
#include "../Shapes/Polyhedron/ConvexHullPool.h"
#include "GenericGJK.h"

namespace Collisions {
    inline std::optional<ContactData> IntersectBoxPolyhedron(World::Data::DataKey keyBox, World::Data::DataKey keyPoly) {
        auto& dataContext = World::Data::DataContext::Get();

        auto* boxPool = dataContext.GetPool<BoxPool>(keyBox.poolId);
        auto* polyPool = dataContext.GetPool<PolyhedronPool>(keyPoly.poolId);
        if (!boxPool || !polyPool) {
            return std::nullopt;
        }

        const Box* box = boxPool->Get(keyBox);
        const Polyhedron* poly = polyPool->Get(keyPoly);
        if (!box || !poly) {
            return std::nullopt;
        }

        auto* hullPool = dataContext.GetPool<ConvexHullPool>(poly->hullKey.poolId);
        if (!hullPool) {
            return std::nullopt;
        }

        const ConvexHull* hull = hullPool->Get(poly->hullKey);
        if (!hull || hull->vertices.empty()) {
            return std::nullopt;
        }

        auto* tfDomain = dataContext.GetPool<Transform::TransformDomain3D>(box->transformKey.poolId);
        if (!tfDomain) {
            return std::nullopt;
        }

        const Detail::OBB obb = Detail::BuildOBB(*box, *tfDomain);
        const Detail::WorldHull worldHull = Detail::BuildWorldHull(*poly, *hull, *tfDomain);

        auto furthestBox = [&](const Vector3f& dir) -> Vector3f {
            Vector3f result = obb.center;
            for (int i = 0; i < 3; i++) {
                const float sign = (obb.axes[i].Dot(dir) >= 0.0f) ? 1.0f : -1.0f;
                result += obb.axes[i] * (sign * obb.extents[i]);
            }
            return result;
        };

        auto furthestPoly = [&](const Vector3f& dir) -> Vector3f {
            return Detail::FindFurthestWorldPoint(worldHull, dir);
        };

        return Detail::RunGenericGJK_EPA(keyBox, obb.center, furthestBox, keyPoly, worldHull.pos, furthestPoly);
    }
}