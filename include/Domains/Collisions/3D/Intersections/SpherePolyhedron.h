#pragma once

#include "../Shapes/Sphere/Sphere.h"
#include "../Shapes/Sphere/SpherePool.h"
#include "../Shapes/Sphere/IntersectSphereSphere.h"
#include "../Shapes/Polyhedron/Polyhedron.h"
#include "../Shapes/Polyhedron/PolyhedronPool.h"
#include "../Shapes/Polyhedron/ConvexHullPool.h"
#include "GenericGJK.h"

namespace Collisions {
    inline std::optional<ContactData> IntersectSpherePolyhedron(World::Data::DataKey keySphere, World::Data::DataKey keyPoly) {
        auto& dataContext = World::Data::DataContext::Get();

        auto* spherePool = dataContext.GetPool<SpherePool>(keySphere.poolId);
        auto* polyPool = dataContext.GetPool<PolyhedronPool>(keyPoly.poolId);
        if (!spherePool || !polyPool) {
            return std::nullopt;
        }

        const Sphere* sphere = spherePool->Get(keySphere);
        const Polyhedron* poly = polyPool->Get(keyPoly);
        if (!sphere || !poly) {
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

        auto* tfDomain = dataContext.GetPool<Transform::TransformDomain3D>(sphere->transformKey.poolId);
        if (!tfDomain) {
            return std::nullopt;
        }

        const Detail::WorldSphere ws = Detail::BuildWorldSphere(*sphere, *tfDomain);
        const Detail::WorldHull worldHull = Detail::BuildWorldHull(*poly, *hull, *tfDomain);

        auto furthestSphere = [&](const Vector3f& dir) -> Vector3f {
            const float len = dir.Magnitude();
            if (len < 1e-6f) {
                return ws.center;
            }
            return ws.center + dir * (ws.radius / len);
        };

        auto furthestPoly = [&](const Vector3f& dir) -> Vector3f {
            return Detail::FindFurthestWorldPoint(worldHull, dir);
        };

        return Detail::RunGenericGJK_EPA(keySphere, ws.center, furthestSphere, keyPoly, worldHull.pos, furthestPoly);
    }
}