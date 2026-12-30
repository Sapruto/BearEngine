#pragma once

#include "ConvexHull.h"
#include "World/Data/DataPool.h"

#include <vector>
#include <utility>
#include <cassert>

namespace Collisions {
    class ConvexHullPool final : public World::Data::DataPool<ConvexHull, ConvexHullPool> {
    public:
        World::Data::DataKey AddHull(ConvexHull hull) {
            hull.RecalculateAABB();
            World::Data::DataId id = this->AddData(std::move(hull));
            return World::Data::DataKey{ id, this->GetPoolId() };
        }

        const ConvexHull* Get(World::Data::DataKey key) const {
            assert(key.poolId == this->GetPoolId() && "PoolId mismatch!");
            return this->GetDataPtrConst(key.dataId);
        }

        bool SetVertices(World::Data::DataKey key, std::vector<Vector3f> vertices) {
            if (key.poolId != this->GetPoolId()) {
                return false;
            }

            ConvexHull* hull = this->GetDataPtr(key.dataId);
            if (!hull) {
                return false;
            }

            hull->vertices = std::move(vertices);
            hull->RecalculateAABB();
            return true;
        }

        bool AddVertex(World::Data::DataKey key, const Vector3f& vertex) {
            if (key.poolId != this->GetPoolId()) {
                return false;
            }

            ConvexHull* hull = this->GetDataPtr(key.dataId);
            if (!hull) {
                return false;
            }

            hull->vertices.push_back(vertex);
            hull->RecalculateAABB();
            return true;
        }

        bool SetCommunications(World::Data::DataKey key, std::vector<std::pair<unsigned int, unsigned int>> communications) {
            if (key.poolId != this->GetPoolId()) {
                return false;
            }

            ConvexHull* hull = this->GetDataPtr(key.dataId);
            if (!hull) {
                return false;
            }

            hull->communications = std::move(communications);
            return true;
        }

        bool RemoveHull(World::Data::DataKey key) {
            if (key.poolId != this->GetPoolId()) {
                return false;
            }
            return this->RemoveData(key.dataId);
        }
    };
}