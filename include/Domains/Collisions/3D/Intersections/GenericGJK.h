#pragma once

#include "../Shapes/Polyhedron/IntersectPolyhedronPolyhedron.h"
#include <optional>
#include <vector>
#include <cmath>

namespace Collisions {
    namespace Detail {
        template<typename SupportFnA, typename SupportFnB>
        inline std::optional<ContactData> RunGenericGJK_EPA(
            World::Data::DataKey keyA, const Vector3f& centerA, SupportFnA&& furthestA,
            World::Data::DataKey keyB, const Vector3f& centerB, SupportFnB&& furthestB)
        {
            auto supportFn = [&](const Vector3f& dir) -> SupportPoint {
                const Vector3f ptA = furthestA(dir);
                const Vector3f ptB = furthestB(-dir);
                return SupportPoint{ ptA - ptB, ptA, ptB };
            };

            Vector3f dir = centerB - centerA;
            if (dir.Dot(dir) < 1e-8f) {
                dir = Vector3f(1.0f, 0.0f, 0.0f);
            }

            SupportPoint support = supportFn(dir);
            Simplex simplex;
            simplex.PushFront(support);

            dir = -support.point;
            if (dir.Dot(dir) < 1e-8f) {
                dir = Vector3f(1.0f, 0.0f, 0.0f);
            }

            bool intersected = false;
            constexpr int maxIterations = 32;
            for (int iter = 0; iter < maxIterations; iter++) {
                support = supportFn(dir);
                if (support.point.Dot(dir) < 0.0f) {
                    return std::nullopt;
                }

                simplex.PushFront(support);
                if (NextSimplex(simplex, dir) || dir.Dot(dir) < 1e-8f) {
                    intersected = true;
                    break;
                }
            }

            if (!intersected) {
                return std::nullopt;
            }

            std::vector<SupportPoint> polytope(simplex.points, simplex.points + simplex.count);
            const Vector3f fallbackDirs[6] = {
                Vector3f(1, 0, 0), Vector3f(-1, 0, 0),
                Vector3f(0, 1, 0), Vector3f(0, -1, 0),
                Vector3f(0, 0, 1), Vector3f(0, 0, -1)
            };
            int dirIdx = 0;
            while (polytope.size() < 4 && dirIdx < 6) {
                SupportPoint sp = supportFn(fallbackDirs[dirIdx++]);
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
                return std::nullopt;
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
                const SupportPoint epaSupport = supportFn(closestFace.normal);
                const float sDistance = epaSupport.point.Dot(closestFace.normal);

                if (sDistance - minDistance < epsilon || iter == maxEpaIterations - 1) {
                    const Vector3f closestPt = closestFace.normal * minDistance;
                    float u, v, w;
                    ComputeBarycentric(closestPt,
                                        polytope[closestFace.i0].point,
                                        polytope[closestFace.i1].point,
                                        polytope[closestFace.i2].point,
                                        u, v, w);

                    const Vector3f worldPointA = polytope[closestFace.i0].pointA * u +
                                                 polytope[closestFace.i1].pointA * v +
                                                 polytope[closestFace.i2].pointA * w;

                    const Vector3f worldPointB = polytope[closestFace.i0].pointB * u +
                                                 polytope[closestFace.i1].pointB * v +
                                                 polytope[closestFace.i2].pointB * w;

                    ContactData contact{};
                    contact.a = keyA;
                    contact.b = keyB;
                    contact.normal = closestFace.normal;
                    contact.points[0] = ContactPoint{ worldPointA, worldPointB, sDistance };
                    contact.pointCount = 1;
                    return contact;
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
                    if (faces[i].normal.Dot(epaSupport.point - polytope[faces[i].i0].point) > 0.0f) {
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
                polytope.push_back(epaSupport);

                for (const auto& edge : horizonEdges) {
                    faces.push_back(MakeEpaFace(polytope, edge.i0, edge.i1, newVertIdx));
                }
            }

            return std::nullopt;
        }
    }
}