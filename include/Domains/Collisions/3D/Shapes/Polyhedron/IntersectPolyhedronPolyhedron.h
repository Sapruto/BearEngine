#pragma once

#include "Domains/Transform/3D/TransformDomain3D.h"
#include "World/Data/DataContext.h"
#include "../../Core/ContactData.h"
#include "ConvexHullPool.h"
#include "PolyhedronPool.h"
#include "Polyhedron.h"

#include <optional>
#include <vector>
#include <cmath>
#include <limits>
#include <algorithm>

namespace Collisions {
    namespace Detail {
        struct WorldHull {
            const std::vector<Vector3f>* vertices = nullptr;
            Vector3f pos;
            Quaternionf rot;
            Quaternionf invRot;
            Vector3f scale;
        };

        struct SupportPoint {
            Vector3f point;
            Vector3f pointA;
            Vector3f pointB;
        };

        struct Simplex {
            SupportPoint points[4];
            int count = 0;

            void PushFront(const SupportPoint& pt) {
                for (int i = std::min(count, 3); i > 0; i--) {
                    points[i] = points[i - 1];
                }
                points[0] = pt;
                if (count < 4) {
                    count++;
                }
            }
        };

        inline WorldHull BuildWorldHull(const Polyhedron& poly,
                                        const ConvexHull& hull,
                                        const Transform::TransformDomain3D& tfDomain) {
            const World::Data::DataId tfId = poly.transformKey.dataId;
            WorldHull wh;
            wh.vertices = &hull.vertices;
            wh.pos = tfDomain.GetGlobalPosition(tfId);
            wh.rot = tfDomain.GetGlobalRotation(tfId);
            wh.invRot = wh.rot.Inverse();
            wh.scale = tfDomain.GetGlobalScale(tfId);
            return wh;
        }

        inline Vector3f FindFurthestWorldPoint(const WorldHull& hull, const Vector3f& worldDir) {
            const Vector3f unrotatedDir = hull.invRot.RotateVector(worldDir);
            const Vector3f localDir(
                unrotatedDir.x * hull.scale.x,
                unrotatedDir.y * hull.scale.y,
                unrotatedDir.z * hull.scale.z
            );

            float maxDot = -std::numeric_limits<float>::max();
            Vector3f bestLocal = (*hull.vertices)[0];

            for (const auto& v : *hull.vertices) {
                const float d = v.Dot(localDir);
                if (d > maxDot) {
                    maxDot = d;
                    bestLocal = v;
                }
            }

            const Vector3f scaledLocal(
                bestLocal.x * hull.scale.x,
                bestLocal.y * hull.scale.y,
                bestLocal.z * hull.scale.z
            );
            return hull.pos + hull.rot.RotateVector(scaledLocal);
        }

        inline SupportPoint ComputeSupport(const WorldHull& a, const WorldHull& b, const Vector3f& dir) {
            const Vector3f ptA = FindFurthestWorldPoint(a, dir);
            const Vector3f ptB = FindFurthestWorldPoint(b, -dir);
            return SupportPoint{ ptA - ptB, ptA, ptB };
        }

        inline bool HandleLine(Simplex& s, Vector3f& dir) {
            const Vector3f a = s.points[0].point;
            const Vector3f b = s.points[1].point;
            const Vector3f ab = b - a;
            const Vector3f ao = -a;

            if (ab.Dot(ao) > 0.0f) {
                dir = ab.Cross(ao).Cross(ab);
                if (dir.Dot(dir) < 1e-8f) {
                    dir = ab.Cross(Vector3f(1.0f, 0.0f, 0.0f));
                    if (dir.Dot(dir) < 1e-8f) {
                        dir = ab.Cross(Vector3f(0.0f, 1.0f, 0.0f));
                    }
                }
            }
            else {
                s.count = 1;
                dir = ao;
            }
            return false;
        }

        inline bool HandleTriangle(Simplex& s, Vector3f& dir) {
            const Vector3f a = s.points[0].point;
            const Vector3f b = s.points[1].point;
            const Vector3f c = s.points[2].point;

            const Vector3f ab = b - a;
            const Vector3f ac = c - a;
            const Vector3f ao = -a;
            const Vector3f abc = ab.Cross(ac);

            if (abc.Cross(ac).Dot(ao) > 0.0f) {
                if (ac.Dot(ao) > 0.0f) {
                    s.points[1] = s.points[2];
                    s.count = 2;
                    dir = ac.Cross(ao).Cross(ac);
                }
                else {
                    s.count = 2;
                    return HandleLine(s, dir);
                }
            }
            else {
                if (ab.Cross(abc).Dot(ao) > 0.0f) {
                    s.count = 2;
                    return HandleLine(s, dir);
                }
                else {
                    if (abc.Dot(ao) > 0.0f) {
                        dir = abc;
                    }
                    else {
                        std::swap(s.points[1], s.points[2]);
                        dir = -abc;
                    }
                }
            }
            return false;
        }

        inline bool HandleTetrahedron(Simplex& s, Vector3f& dir) {
            const Vector3f a = s.points[0].point;
            const Vector3f b = s.points[1].point;
            const Vector3f c = s.points[2].point;
            const Vector3f d = s.points[3].point;

            const Vector3f ab = b - a;
            const Vector3f ac = c - a;
            const Vector3f ad = d - a;
            const Vector3f ao = -a;

            const Vector3f abc = ab.Cross(ac);
            const Vector3f acd = ac.Cross(ad);
            const Vector3f adb = ad.Cross(ab);

            if (abc.Dot(ao) > 0.0f) {
                s.count = 3;
                return HandleTriangle(s, dir);
            }
            if (acd.Dot(ao) > 0.0f) {
                s.points[1] = s.points[2];
                s.points[2] = s.points[3];
                s.count = 3;
                return HandleTriangle(s, dir);
            }
            if (adb.Dot(ao) > 0.0f) {
                s.points[2] = s.points[1];
                s.points[1] = s.points[3];
                s.count = 3;
                return HandleTriangle(s, dir);
            }

            return true;
        }

        inline bool NextSimplex(Simplex& s, Vector3f& dir) {
            if (s.count == 2) {
                return HandleLine(s, dir);
            }
            else if (s.count == 3) {
                return HandleTriangle(s, dir);
            }
            else if (s.count == 4) {
                return HandleTetrahedron(s, dir);
            }
            return false;
        }

        inline bool RunGJK(const WorldHull& a, const WorldHull& b, Simplex& outSimplex) {
            Vector3f dir = b.pos - a.pos;
            if (dir.Dot(dir) < 1e-8f) {
                dir = Vector3f(1.0f, 0.0f, 0.0f);
            }

            SupportPoint support = ComputeSupport(a, b, dir);
            outSimplex.count = 0;
            outSimplex.PushFront(support);

            dir = -support.point;
            if (dir.Dot(dir) < 1e-8f) {
                dir = Vector3f(1.0f, 0.0f, 0.0f);
            }

            constexpr int maxIterations = 32;
            for (int iter = 0; iter < maxIterations; iter++) {
                support = ComputeSupport(a, b, dir);
                if (support.point.Dot(dir) < 0.0f) {
                    return false;
                }

                outSimplex.PushFront(support);
                if (NextSimplex(outSimplex, dir)) {
                    return true;
                }
                if (dir.Dot(dir) < 1e-8f) {
                    return true;
                }
            }
            return false;
        }
        struct EpaFace {
            int i0, i1, i2;
            Vector3f normal;
            float distance;
        };

        struct EpaEdge {
            int i0, i1;
        };

        inline EpaFace MakeEpaFace(const std::vector<SupportPoint>& polytope, int i0, int i1, int i2) {
            const Vector3f& v0 = polytope[i0].point;
            const Vector3f& v1 = polytope[i1].point;
            const Vector3f& v2 = polytope[i2].point;

            Vector3f normal = (v1 - v0).Cross(v2 - v0);
            const float len = normal.Magnitude();
            if (len > 1e-6f) {
                normal = normal * (1.0f / len);
            }
            else {
                normal = Vector3f(0.0f, 1.0f, 0.0f);
            }

            float dist = normal.Dot(v0);
            if (dist < 0.0f) {
                normal = -normal;
                dist = -dist;
                std::swap(i1, i2);
            }

            return EpaFace{ i0, i1, i2, normal, dist };
        }

        inline void ComputeBarycentric(const Vector3f& p,
                                        const Vector3f& a, const Vector3f& b, const Vector3f& c,
                                        float& outU, float& outV, float& outW) {
            const Vector3f v0 = b - a;
            const Vector3f v1 = c - a;
            const Vector3f v2 = p - a;

            const float d00 = v0.Dot(v0);
            const float d01 = v0.Dot(v1);
            const float d11 = v1.Dot(v1);
            const float d20 = v2.Dot(v0);
            const float d21 = v2.Dot(v1);

            const float denom = d00 * d11 - d01 * d01;
            if (std::fabs(denom) < 1e-8f) {
                outU = 1.0f;
                outV = 0.0f;
                outW = 0.0f;
                return;
            }

            outV = (d11 * d20 - d01 * d21) / denom;
            outW = (d00 * d21 - d01 * d20) / denom;
            outU = 1.0f - outV - outW;
        }

        inline bool RunEPA(const WorldHull& a, const WorldHull& b, const Simplex& simplex,
                            Vector3f& outNormal, float& outPenetration,
                            Vector3f& outPointA, Vector3f& outPointB) {
            std::vector<SupportPoint> polytope(simplex.points, simplex.points + simplex.count);

            const Vector3f fallbackDirs[6] = {
                Vector3f(1, 0, 0), Vector3f(-1, 0, 0),
                Vector3f(0, 1, 0), Vector3f(0, -1, 0),
                Vector3f(0, 0, 1), Vector3f(0, 0, -1)
            };
            int dirIdx = 0;
            while (polytope.size() < 4 && dirIdx < 6) {
                SupportPoint sp = ComputeSupport(a, b, fallbackDirs[dirIdx++]);
                bool duplicate = false;
                for (const auto& existing : polytope) {
                    if ((existing.point - sp.point).Dot(existing.point - sp.point) < 1e-6f) {
                        duplicate = true;
                        break;
                    }
                }
                if (!duplicate) {
                    polytope.push_back(sp);
                }
            }
            if (polytope.size() < 4) {
                return false;
            }

            std::vector<EpaFace> faces = {
                MakeEpaFace(polytope, 0, 1, 2),
                MakeEpaFace(polytope, 0, 3, 1),
                MakeEpaFace(polytope, 0, 2, 3),
                MakeEpaFace(polytope, 1, 3, 2)
            };

            constexpr int maxEpaIterations = 48;
            constexpr float epsilon = 1e-4f;

            for (int iter = 0; iter < maxEpaIterations; iter++) {
                int minFaceIdx = 0;
                float minDistance = faces[0].distance;

                for (int i = 1; i < static_cast<int>(faces.size()); i++) {
                    if (faces[i].distance < minDistance) {
                        minDistance = faces[i].distance;
                        minFaceIdx = i;
                    }
                }

                const EpaFace closestFace = faces[minFaceIdx];
                const SupportPoint support = ComputeSupport(a, b, closestFace.normal);
                const float sDistance = support.point.Dot(closestFace.normal);

                if (sDistance - minDistance < epsilon || iter == maxEpaIterations - 1) {
                    outNormal = closestFace.normal;
                    outPenetration = sDistance;

                    const Vector3f closestPt = closestFace.normal * minDistance;
                    float u, v, w;
                    ComputeBarycentric(closestPt,
                                        polytope[closestFace.i0].point,
                                        polytope[closestFace.i1].point,
                                        polytope[closestFace.i2].point,
                                        u, v, w);

                    outPointA = polytope[closestFace.i0].pointA * u +
                                polytope[closestFace.i1].pointA * v +
                                polytope[closestFace.i2].pointA * w;

                    outPointB = polytope[closestFace.i0].pointB * u +
                                polytope[closestFace.i1].pointB * v +
                                polytope[closestFace.i2].pointB * w;
                    return true;
                }

                std::vector<EpaEdge> horizonEdges;
                auto addEdge = [&](int idx0, int idx1) {
                    for (auto it = horizonEdges.begin(); it != horizonEdges.end(); ++it) {
                        if (it->i0 == idx1 && it->i1 == idx0) {
                            horizonEdges.erase(it);
                            return;
                        }
                    }
                    horizonEdges.push_back(EpaEdge{ idx0, idx1 });
                };

                for (int i = static_cast<int>(faces.size()) - 1; i >= 0; i--) {
                    if (faces[i].normal.Dot(support.point - polytope[faces[i].i0].point) > 0.0f) {
                        addEdge(faces[i].i0, faces[i].i1);
                        addEdge(faces[i].i1, faces[i].i2);
                        addEdge(faces[i].i2, faces[i].i0);
                        faces.erase(faces.begin() + i);
                    }
                }

                if (horizonEdges.empty()) {
                    break;
                }

                const int newVertIdx = static_cast<int>(polytope.size());
                polytope.push_back(support);

                for (const auto& edge : horizonEdges) {
                    faces.push_back(MakeEpaFace(polytope, edge.i0, edge.i1, newVertIdx));
                }
            }

            return false;
        }
    }

    inline std::optional<ContactData> IntersectPolyhedronPolyhedron(World::Data::DataKey keyA, World::Data::DataKey keyB) {
        auto& dataContext = World::Data::DataContext::Get();

        auto* pool1 = dataContext.GetPool<PolyhedronPool>(keyA.poolId);
        auto* pool2 = dataContext.GetPool<PolyhedronPool>(keyB.poolId);
        if (!pool1 || !pool2) {
            return std::nullopt;
        }

        const Polyhedron* poly1 = pool1->Get(keyA);
        const Polyhedron* poly2 = pool2->Get(keyB);
        if (!poly1 || !poly2) {
            return std::nullopt;
        }

        auto* hullPool1 = dataContext.GetPool<ConvexHullPool>(poly1->hullKey.poolId);
        auto* hullPool2 = dataContext.GetPool<ConvexHullPool>(poly2->hullKey.poolId);
        if (!hullPool1 || !hullPool2) {
            return std::nullopt;
        }

        const ConvexHull* hull1 = hullPool1->Get(poly1->hullKey);
        const ConvexHull* hull2 = hullPool2->Get(poly2->hullKey);
        if (!hull1 || !hull2 || hull1->vertices.empty() || hull2->vertices.empty()) {
            return std::nullopt;
        }

        auto* tfDomain = dataContext.GetPool<Transform::TransformDomain3D>(poly1->transformKey.poolId);
        if (!tfDomain) {
            return std::nullopt;
        }

        const Detail::WorldHull worldA = Detail::BuildWorldHull(*poly1, *hull1, *tfDomain);
        const Detail::WorldHull worldB = Detail::BuildWorldHull(*poly2, *hull2, *tfDomain);

        Detail::Simplex simplex;
        if (!Detail::RunGJK(worldA, worldB, simplex)) {
            return std::nullopt;
        }

        Vector3f normal = Vector3f::Zero();
        float penetration = 0.0f;
        Vector3f worldPointA = Vector3f::Zero();
        Vector3f worldPointB = Vector3f::Zero();

        if (!Detail::RunEPA(worldA, worldB, simplex, normal, penetration, worldPointA, worldPointB)) {
            return std::nullopt;
        }

        ContactData contact{};
        contact.a = keyA;
        contact.b = keyB;
        contact.normal = normal;
        contact.points[0] = ContactPoint{ worldPointA, worldPointB, penetration };
        contact.pointCount = 1;

        return contact;
    }
}