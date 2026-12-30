#pragma once

#include "Details.h"
#include "Box.h"
#include "BoxPool.h"
#include "../../Core/ContactData.h"
#include "Domains/Transform/3D/TransformDomain3D.h"
#include "World/Data/DataContext.h"

#include <optional>
#include <cmath>
#include <algorithm>
#include <limits>

namespace Collisions {
    inline std::optional<ContactData> IntersectBoxBox(World::Data::DataKey keyA, World::Data::DataKey keyB) {
        auto& dataContext = World::Data::DataContext::Get();

        auto* pool1 = dataContext.GetPool<BoxPool>(keyA.poolId);
        auto* pool2 = dataContext.GetPool<BoxPool>(keyB.poolId);
        if (!pool1 || !pool2) return std::nullopt;

        const Box* box1 = pool1->Get(keyA);
        const Box* box2 = pool2->Get(keyB);
        if (!box1 || !box2) return std::nullopt;

        auto* tfDomain = dataContext.GetPool<Transform::TransformDomain3D>(box1->transformKey.poolId);
        if (!tfDomain) return std::nullopt;

        const Detail::OBB a = Detail::BuildOBB(*box1, *tfDomain);
        const Detail::OBB b = Detail::BuildOBB(*box2, *tfDomain);

        const Vector3f toCenter = b.center - a.center;

        float minPenetration = std::numeric_limits<float>::max();
        Vector3f bestAxis = Vector3f::Zero();
        int bestAxisIndex = -1;

        auto testAxis = [&](const Vector3f& axis, int axisIndex, float bias) -> bool {
            const float len = axis.Magnitude();
            if (len < 1e-5f) return true;

            const Vector3f n = axis * (1.0f / len);
            const float dist = std::fabs(toCenter.Dot(n));
            const float rA = Detail::ProjectOBB(a, n);
            const float rB = Detail::ProjectOBB(b, n);
            const float overlap = (rA + rB) - dist;

            if (overlap <= 0.0f) return false;

            if (overlap * bias < minPenetration) {
                minPenetration = overlap;
                bestAxis = (toCenter.Dot(n) >= 0.0f) ? n : -n;
                bestAxisIndex = axisIndex;
            }
            return true;
        };

        for (int i = 0; i < 3; i++) {
            if (!testAxis(a.axes[i], i, 0.99f)) return std::nullopt;
        }

        for (int i = 0; i < 3; i++) {
            if (!testAxis(b.axes[i], 3 + i, 0.99f)) return std::nullopt;
        }

        for (int i = 0; i < 3; i++) {
            for (int j = 0; j < 3; j++) {
                if (!testAxis(a.axes[i].Cross(b.axes[j]), 6 + i * 3 + j, 1.0f)) return std::nullopt;
            }
        }

        ContactData contact{};
        contact.a = keyA;
        contact.b = keyB;
        contact.normal = bestAxis;

        if (bestAxisIndex >= 6) {
            const int edgeIdx = bestAxisIndex - 6;
            const int i = edgeIdx / 3;
            const int j = edgeIdx % 3;

            Vector3f ptA = a.center;
            Vector3f ptB = b.center;

            for (int k = 0; k < 3; ++k) {
                if (k != i) {
                    const float sign = (a.axes[k].Dot(bestAxis) > 0.0f) ? 1.0f : -1.0f;
                    ptA += a.axes[k] * (sign * a.extents[k]);
                }
                if (k != j) {
                    const float sign = (b.axes[k].Dot(bestAxis) < 0.0f) ? 1.0f : -1.0f;
                    ptB += b.axes[k] * (sign * b.extents[k]);
                }
            }

            Vector3f cA, cB;
            Detail::ClosestPointsOnEdges(ptA, a.axes[i], a.extents[i], ptB, b.axes[j], b.extents[j], cA, cB);

            contact.points[0] = ContactPoint{ cA, cB, minPenetration };
            contact.pointCount = 1;
        }
        else {
            const bool refIsA = (bestAxisIndex < 3);
            const Detail::OBB& refBox = refIsA ? a : b;
            const Detail::OBB& incBox = refIsA ? b : a;
            const int refAxisIdx = refIsA ? bestAxisIndex : (bestAxisIndex - 3);
            const Vector3f refNormal = refIsA ? bestAxis : -bestAxis;

            Vector3f poly1[8];
            Vector3f poly2[8];
            Detail::GetIncidentFace(incBox, -refNormal, poly1);
            int vertCount = 4;

            const int uAxis = (refAxisIdx + 1) % 3;
            const int vAxis = (refAxisIdx + 2) % 3;

            const Vector3f sideNormals[4] = {
                refBox.axes[uAxis], -refBox.axes[uAxis],
                refBox.axes[vAxis], -refBox.axes[vAxis]
            };
            const float sideOffsets[4] = {
                refBox.center.Dot(refBox.axes[uAxis]) + refBox.extents[uAxis],
                -refBox.center.Dot(refBox.axes[uAxis]) + refBox.extents[uAxis],
                refBox.center.Dot(refBox.axes[vAxis]) + refBox.extents[vAxis],
                -refBox.center.Dot(refBox.axes[vAxis]) + refBox.extents[vAxis]
            };

            Vector3f* src = poly1;
            Vector3f* dst = poly2;
            for (int p = 0; p < 4; ++p) {
                vertCount = Detail::ClipPolygonAgainstPlane(src, vertCount, sideNormals[p], sideOffsets[p], dst);
                std::swap(src, dst);
                if (vertCount == 0) break;
            }

            const float refPlaneOffset = refBox.center.Dot(refNormal) + refBox.extents[refAxisIdx];
            for (int v = 0; v < vertCount && contact.pointCount < 4; ++v) {
                const float depth = refPlaneOffset - src[v].Dot(refNormal);
                if (depth >= 0.0f) {
                    const Vector3f ptOnRef = src[v] + refNormal * depth;
                    const Vector3f ptOnInc = src[v];

                    contact.points[contact.pointCount++] = ContactPoint{
                        refIsA ? ptOnRef : ptOnInc,
                        refIsA ? ptOnInc : ptOnRef,
                        depth
                    };
                }
            }
        }

        if (contact.pointCount == 0) return std::nullopt;
        return contact;
    }
}