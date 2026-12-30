#pragma once

#include "BaseShape.h"
#include "IBroadphase.h"
#include "Math/Geometry/AABB.h"
#include "World/Data/DataPool.h"

#include <unordered_map>
#include <vector>
#include <memory>
#include <type_traits>
#include <cassert>

namespace Collisions {
    template<typename T>
    concept ShapeType = std::is_base_of_v<BaseShape, T> && World::Data::PoolData<T>;

    class IShapePool {
    public:
        virtual ~IShapePool() = default;

        virtual World::Data::PoolId GetShapePoolId() const = 0;
        virtual bool IsAlive(World::Data::DataKey key) const = 0;
        virtual bool RemoveShape(World::Data::DataKey key) = 0;
        virtual void CollectBroadphaseEntries(std::vector<BroadphaseEntry>& outEntries) const = 0;
        virtual void ClearPool() = 0;
    };
    
    template<ShapeType ShapeT, typename Derived = void>
    class TypedShapePool : public World::Data::DataPool<ShapeT, std::conditional_t<std::is_void_v<Derived>, TypedShapePool<ShapeT>, Derived>> , public IShapePool 
    {
    protected:
        virtual AABB_3D ComputeShapeAABB(const ShapeT& shape) const = 0;

    public:
        virtual ~TypedShapePool() = default;

        World::Data::DataKey AddShape(ShapeT data) {
            World::Data::DataId id = this->AddData(std::move(data));
            return World::Data::DataKey{ id, this->GetPoolId() };
        }

        ShapeT* Get(World::Data::DataKey key) {
            assert(key.poolId == this->GetPoolId() && "PoolId mismatch!");
            return this->GetDataPtr(key.dataId);
        }

        const ShapeT* Get(World::Data::DataKey key) const {
            assert(key.poolId == this->GetPoolId() && "PoolId mismatch!");
            return this->GetDataPtrConst(key.dataId);
        }

        World::Data::PoolId GetShapePoolId() const override {
            return this->GetPoolId();
        }

        bool IsAlive(World::Data::DataKey key) const override {
            return key.poolId == this->GetPoolId() && this->GetDataPtrConst(key.dataId) != nullptr;
        }

        bool RemoveShape(World::Data::DataKey key) override {
            if (key.poolId != this->GetPoolId()) return false;
            return this->RemoveData(key.dataId);
        }

        void CollectBroadphaseEntries(std::vector<BroadphaseEntry>& outEntries) const override {
            const World::Data::PoolId poolId = this->GetPoolId();
            this->ForEachWithId([&](World::Data::DataId id, const ShapeT& shape) {
                outEntries.push_back(BroadphaseEntry{
                    World::Data::DataKey{ id, poolId },
                    ComputeShapeAABB(shape)
                });
            });
        }

        void ClearPool() override {
            this->Clear();
        }
    };

    class ShapeRegistry {
    private:
        std::unordered_map<World::Data::PoolId, std::unique_ptr<IShapePool>> shapePools;

    public:
        template<typename PoolT>
            requires std::is_base_of_v<IShapePool, PoolT>
        PoolT* RegisterPool() {
            auto pool = std::make_unique<PoolT>();
            auto* ptr = pool.get();
            shapePools[ptr->GetShapePoolId()] = std::move(pool);
            return ptr;
        }

        bool IsAlive(World::Data::DataKey key) const {
            const auto* pool = GetRawPool(key.poolId);
            return pool != nullptr && pool->IsAlive(key);
        }

        bool DestroyShape(World::Data::DataKey key) {
            if (auto* pool = GetRawPool(key.poolId)) {
                return pool->RemoveShape(key);
            }
            return false;
        }

        void CollectAllBroadphaseEntries(std::vector<BroadphaseEntry>& outEntries) const {
            outEntries.clear();
            for (const auto& [poolId, pool] : shapePools) {
                pool->CollectBroadphaseEntries(outEntries);
            }
        }

        IShapePool* GetRawPool(World::Data::PoolId poolId) {
            auto it = shapePools.find(poolId);
            return it != shapePools.end() ? it->second.get() : nullptr;
        }

        const IShapePool* GetRawPool(World::Data::PoolId poolId) const {
            auto it = shapePools.find(poolId);
            return it != shapePools.end() ? it->second.get() : nullptr;
        }

        template<typename PoolT>
            requires (std::is_base_of_v<IShapePool, PoolT>)
        PoolT* GetPool() {
            for (auto& [id, pool] : shapePools) {
                if (auto* casted = dynamic_cast<PoolT*>(pool.get())) {
                    return casted;
                }
            }
            return nullptr;
        }

        template<typename PoolT>
            requires (std::is_base_of_v<IShapePool, PoolT>)
        const PoolT* GetPool() const {
            for (const auto& [id, pool] : shapePools) {
                if (const auto* casted = dynamic_cast<const PoolT*>(pool.get())) {
                    return casted;
                }
            }
            return nullptr;
        }
    };
}