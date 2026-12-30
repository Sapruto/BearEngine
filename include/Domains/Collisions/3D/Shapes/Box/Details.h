#pragma once

#include "Box.h"
#include "Domains/Transform/3D/TransformDomain3D.h"
#include "Math/Geometry/AABB.h"

#include <cmath>
#include <algorithm>

namespace Collisions {
    namespace Detail {
        struct OBB {
            Vector3f center;
            Vector3f axes[3];
            float extents[3];
        };


        inline OBB BuildOBB(const Box& box, const Transform::TransformDomain3D& tfDomain) {
            const World::Data::DataId tfId = box.transformKey.dataId;

            const Vector3f pos = tfDomain.GetGlobalPosition(tfId);
            const Quaternionf rot = tfDomain.GetGlobalRotation(tfId);
            const Vector3f scale = tfDomain.GetGlobalScale(tfId);

            const Vector3f localCenter = (box.aabb.min + box.aabb.max) * 0.5f;
            const Vector3f localHalfExtents = (box.aabb.max - box.aabb.min) * 0.5f;

            const Vector3f scaledLocalCenter(
                localCenter.x * scale.x,
                localCenter.y * scale.y,
                localCenter.z * scale.z
            );

            OBB obb;
            obb.center = pos + rot.RotateVector(scaledLocalCenter);
            obb.axes[0] = rot.RotateVector(Vector3f(1.0f, 0.0f, 0.0f)).Normalized();
            obb.axes[1] = rot.RotateVector(Vector3f(0.0f, 1.0f, 0.0f)).Normalized();
            obb.axes[2] = rot.RotateVector(Vector3f(0.0f, 0.0f, 1.0f)).Normalized();

            obb.extents[0] = localHalfExtents.x * std::fabs(scale.x);
            obb.extents[1] = localHalfExtents.y * std::fabs(scale.y);
            obb.extents[2] = localHalfExtents.z * std::fabs(scale.z);
            return obb;
        }

        inline float ProjectOBB(const OBB& obb, const Vector3f& axis) {
            return obb.extents[0] * std::fabs(obb.axes[0].Dot(axis)) +
                   obb.extents[1] * std::fabs(obb.axes[1].Dot(axis)) +
                   obb.extents[2] * std::fabs(obb.axes[2].Dot(axis));
        }

        inline void GetIncidentFace(const OBB& obb, const Vector3f& normal, Vector3f outVerts[4]) {
            int bestAxis = 0;
            float maxDot = -1.0f;
            float sign = 1.0f;

            for (int i = 0; i < 3; i++) {
                const float d = obb.axes[i].Dot(normal);
                const float absD = std::fabs(d);
                if (absD > maxDot) {
                    maxDot = absD;
                    bestAxis = i;
                    sign = (d >= 0.0f) ? 1.0f : -1.0f;
                }
            }

            const int uAxis = (bestAxis + 1) % 3;
            const int vAxis = (bestAxis + 2) % 3;

            const Vector3f faceCenter = obb.center + obb.axes[bestAxis] * (sign * obb.extents[bestAxis]);
            const Vector3f u = obb.axes[uAxis] * obb.extents[uAxis];
            const Vector3f v = obb.axes[vAxis] * obb.extents[vAxis];

            outVerts[0] = faceCenter - u - v;
            outVerts[1] = faceCenter + u - v;
            outVerts[2] = faceCenter + u + v;
            outVerts[3] = faceCenter - u + v;
        }

        inline int ClipPolygonAgainstPlane(const Vector3f* inVerts, int inCount,
                                            const Vector3f& planeNormal, float planeOffset,
                                            Vector3f* outVerts) {
            int outCount = 0;
            if (inCount == 0) return 0;

            Vector3f prevVert = inVerts[inCount - 1];
            float prevDist = prevVert.Dot(planeNormal) - planeOffset;

            for (int i = 0; i < inCount; i++) {
                const Vector3f currVert = inVerts[i];
                const float currDist = currVert.Dot(planeNormal) - planeOffset;

                if (currDist <= 0.0f) {
                    if (prevDist > 0.0f) {
                        const float t = prevDist / (prevDist - currDist);
                        outVerts[outCount++] = prevVert + (currVert - prevVert) * t;
                    }
                    outVerts[outCount++] = currVert;
                }
                else if (prevDist <= 0.0f) {
                    const float t = prevDist / (prevDist - currDist);
                    outVerts[outCount++] = prevVert + (currVert - prevVert) * t;
                }

                prevVert = currVert;
                prevDist = currDist;
            }
            return outCount;
        }

        inline void ClosestPointsOnEdges(const Vector3f& p1, const Vector3f& d1, float len1,
                                            const Vector3f& p2, const Vector3f& d2, float len2,
                                            Vector3f& outPt1, Vector3f& outPt2) {
            const Vector3f r = p1 - p2;
            const float b = d1.Dot(d2);
            const float e = d2.Dot(r);
            const float c = d1.Dot(r);
            const float denom = 1.0f - b * b;

            float s = 0.0f;
            if (denom > 1e-6f) {
                s = std::clamp((b * e - c) / denom, -len1, len1);
            }
            const float t = std::clamp(b * s + e, -len2, len2);
            s = std::clamp(b * t - c, -len1, len1);

            outPt1 = p1 + d1 * s;
            outPt2 = p2 + d2 * t;
        }
    }
}