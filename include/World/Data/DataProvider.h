#pragma once

#include "Logger/Logger.h"
#include "General/TypeGeneration/TypeId.h"
#include "Types.h"
#include "DataContainer.h"
#include "IDataPool.h"
#include "DataPool.h"

#include "../Models/SceneModel.h"

#include <unordered_map>

namespace World::Data {
    using ContainerPool = DataPool<DataContainer>;

    class DataProvider : public Models::SceneModelT<DataContainer> {
    private:
        struct PoolEntry {
            IDataPool* pool = nullptr;
            General::Typing::TypeId type{};
        };

        std::unordered_map<PoolId, PoolEntry> pools;
        std::unordered_map<General::Typing::TypeId, IDataPool*> typeToPool;

    public:
        DataProvider() = default;
        ~DataProvider() = default;

        template<PoolData DataT>
        bool RegisterPool(DataPool<DataT>* pool) {
            if (!pool) return false;

            const PoolId id = pool->GetPoolId();
            const General::Typing::TypeId type = General::Typing::GetTypeId<DataT>();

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
            auto it = typeToPool.find(General::Typing::GetTypeId<DataT>());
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

        void OnRegister([[maybe_unused]] DataContainer& container) override {}

        void OnUnregister(DataContainer& container) override {
            for (const DataKey& key : container.dataKeys) {
                RemoveData(key);
            }
            container.dataKeys.clear();
        }
    };
}