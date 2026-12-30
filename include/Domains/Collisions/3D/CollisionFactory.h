#pragma once

#include "Core/ShapeRegistry.h"
#include "Core/CollisionDetector.h"
#include "Core/CollisionDomain.h"
#include "Broadphases/SpatialGridBroadphase.h"

#include "Shapes/Box/BoxPool.h"
#include "Shapes/Box/IntersectBoxBox.h"

#include "Shapes/Sphere/SpherePool.h"
#include "Shapes/Sphere/IntersectSphereSphere.h"

#include "Shapes/Polyhedron/PolyhedronPool.h"
#include "Shapes/Polyhedron/IntersectPolyhedronPolyhedron.h"

#include "Intersections/BoxSphere.h"
#include "Intersections/BoxPolyhedron.h"
#include "Intersections/SpherePolyhedron.h"

#include <memory>
#include <cassert>

namespace Collisions {
    class CollisionFactory {
    public:
        static ShapeRegistry CreateRegistry() {
            ShapeRegistry registry;

            registry.RegisterPool<BoxPool>();
            registry.RegisterPool<SpherePool>();
            registry.RegisterPool<PolyhedronPool>();

            return registry;
        }

        static CollisionDetector CreateDetector(const ShapeRegistry& registry) {
            CollisionDetector detector;

            const auto* boxPool = registry.GetPool<BoxPool>();
            const auto* spherePool = registry.GetPool<SpherePool>();
            const auto* polyPool = registry.GetPool<PolyhedronPool>();

            assert(boxPool && spherePool && polyPool && "All shape pools must be registered in ShapeRegistry!");

            detector.RegisterCollision<BoxPool, BoxPool, &IntersectBoxBox>(*boxPool, *boxPool);
            detector.RegisterCollision<SpherePool, SpherePool, &IntersectSphereSphere>(*spherePool, *spherePool);
            detector.RegisterCollision<PolyhedronPool, PolyhedronPool, &IntersectPolyhedronPolyhedron>(*polyPool, *polyPool);

            detector.RegisterCollision<BoxPool, SpherePool, &IntersectBoxSphere>(*boxPool, *spherePool);
            detector.RegisterCollision<BoxPool, PolyhedronPool, &IntersectBoxPolyhedron>(*boxPool, *polyPool);
            detector.RegisterCollision<SpherePool, PolyhedronPool, &IntersectSpherePolyhedron>(*spherePool, *polyPool);

            return detector;
        }

        static std::unique_ptr<CollisionDomain> CreateDomain(float broadphaseCellScale = 2.0f) {
            auto domain = std::make_unique<CollisionDomain>(
                std::make_unique<SpatialGridBroadphase>(broadphaseCellScale)
            );

            domain->GetRegistry() = CreateRegistry();
            domain->GetDetector() = CreateDetector(domain->GetRegistry());

            return domain;
        }
    };
}