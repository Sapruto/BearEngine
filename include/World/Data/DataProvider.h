#pragma once

#include "Logger/Logger.h"
#include "Types.h"
#include "DataContainer.h"
#include "DataPool.h"

#include "../Models/SceneModel.h"

#include <typeindex>
#include <unordered_map>

namespace World::Data {
    using ContainerPool = DataPool<DataContainer>;

    class DataProvider : public Models::SceneModelT<DataContainer> {
    private:
        struct PoolEntry {
            IDataPool* pool = nullptr;
            std::type_index type = typeid(void);
        };

        std::unordered_map<PoolId, PoolEntry> pools;
        std::unordered_map<std::type_index, IDataPool*> typeToPool;

        ContainerPool containerPool;

    public:
        DataProvider() {
            RegisterPool(&containerPool);
        }

        template<PoolData DataT>
        bool RegisterPool(DataPool<DataT>* pool) {
            if (!pool) return false;

            const PoolId id = pool->GetPoolId();
            const std::type_index type = std::type_index(typeid(DataT));

            if (pools.contains(id)) {
                Logging::LoggerFacade::Error("RegisterPool: PoolId already registered");
                return false;
            }

            if (typeToPool.contains(type)) {
                Logging::LoggerFacade::Error("RegisterPool: Pool for this DataT type already registered");
                return false;
            }

            pools.emplace(id, PoolEntry{ pool, type });
            typeToPool.emplace(type, pool);
            return true;
        }

        template<PoolData DataT>
        DataPool<DataT>* GetPoolWithType() {
            auto it = typeToPool.find(std::type_index(typeid(DataT)));
            if (it == typeToPool.end()) return nullptr;
            return static_cast<DataPool<DataT>*>(it->second);
        }

        void UnregisterPool(PoolId poolId) {
            auto it = pools.find(poolId);
            if (it == pools.end()) return;

            typeToPool.erase(it->second.type);
            pools.erase(it);
        }

        template<PoolData DataT>
        DataId AddData(DataT data) {
            auto* pool = GetPoolWithType<DataT>();
            if (!pool) return InvalidDataId;

            return pool->AddData(std::move(data));
        }

        template<PoolData DataT>
        typename DataPool<DataT>::AddDataResult AddDataAndGet(DataT data) {
            auto* pool = GetPoolWithType<DataT>();
            if (!pool) return {};

            return pool->AddDataAndGet(std::move(data));
        }

        template<PoolData DataT>
        bool RemoveData(DataId dataId) {
            auto* pool = GetPoolWithType<DataT>();
            if (!pool) return false;

            return pool->RemoveData(dataId);
        }

        bool RemoveData(DataKey key) {
            auto it = pools.find(key.poolId);
            if (it == pools.end() || it->second.pool == nullptr) return false;

            return it->second.pool->RemoveData(key.dataId);
        }

        template<PoolData DataT>
        DataT* GetDataPtr(DataKey key) {
            auto it = pools.find(key.poolId);
            if (it == pools.end()) {
                Logging::LoggerFacade::Error("PoolId not found");
                return nullptr;
            }

            const PoolEntry& entry = it->second;

            if (entry.type != std::type_index(typeid(DataT))) {
                Logging::LoggerFacade::Error("Request to get DataT from pool with different type");
                return nullptr;
            }

            if (entry.pool == nullptr) {
                Logging::LoggerFacade::Warn("Pool destroyed");
                return nullptr;
            }

            auto* pool = static_cast<DataPool<DataT>*>(entry.pool);
            return pool->GetDataPtr(key.dataId);
        }

        ContainerPool* GetContainerPool() { return &containerPool; }
    };
}