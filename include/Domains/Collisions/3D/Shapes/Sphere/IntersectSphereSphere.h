#pragma once

#include "Details.h"
#include "Sphere.h"
#include "SpherePool.h"
#include "../../Core/ContactData.h"
#include "Domains/Transform/3D/TransformDomain3D.h"
#include "World/Data/DataContext.h"

#include <optional>
#include <cmath>

namespace Collisions {
    inline std::optional<ContactData> IntersectSphereSphere(World::Data::DataKey keyA, World::Data::DataKey keyB) {
        auto& dataContext = World::Data::DataContext::Get();

        auto* pool1 = dataContext.GetPool<SpherePool>(keyA.poolId);
        auto* pool2 = dataContext.GetPool<SpherePool>(keyB.poolId);
        if (!pool1 || !pool2) {
            return std::nullopt;
        }

        const Sphere* sphere1 = pool1->Get(keyA);
        const Sphere* sphere2 = pool2->Get(keyB);
        if (!sphere1 || !sphere2) {
            return std::nullopt;
        }

        auto* tfDomain = dataContext.GetPool<Transform::TransformDomain3D>(sphere1->transformKey.poolId);
        if (!tfDomain) {
            return std::nullopt;
        }

        const Detail::WorldSphere a = Detail::BuildWorldSphere(*sphere1, *tfDomain);
        const Detail::WorldSphere b = Detail::BuildWorldSphere(*sphere2, *tfDomain);

        const Vector3f toCenter = b.center - a.center;
        const float distSq = toCenter.Dot(toCenter);
        const float radiusSum = a.radius + b.radius;

        if (distSq > radiusSum * radiusSum) {
            return std::nullopt;
        }

        const float dist = std::sqrt(distSq);
        const Vector3f normal = (dist > 1e-6f) ? (toCenter * (1.0f / dist)) : Vector3f(0.0f, 1.0f, 0.0f);
        const float penetration = radiusSum - dist;

        ContactData contact{};
        contact.a = keyA;
        contact.b = keyB;
        contact.normal = normal;
        contact.points[0] = ContactPoint{
            a.center + normal * a.radius,
            b.center - normal * b.radius,
            penetration
        };
        contact.pointCount = 1;

        return contact;
    }
}