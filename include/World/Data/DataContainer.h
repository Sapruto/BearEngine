#pragma once

#include "Types.h"
#include "DataTag.h"
#include "IDataPool.h"
#include "DataContext.h"

#include "../Models/ObjectModel.h"

#include <vector>

namespace World::Data {
    struct DataContainer : public DataTag, public Models::ObjectModelT<DataContainer> {
    private:
        Objects::Object* owner = nullptr;

    public:
        std::vector<DataKey> dataKeys;

        void OnAttach(Objects::Object* object) override { owner = object; }
        void OnDetach() override { owner = nullptr; }

        Objects::Object* GetOwner() { return owner; }

        template<typename PoolT, typename DataT>
        DataKey Add(PoolT& pool, DataT&& data) {
            const DataId dataId = pool.AddData(std::forward<DataT>(data));
            const DataKey key{ pool.GetPoolId(), dataId };
            dataKeys.push_back(key);
            return key;
        }

        template<typename PoolT, typename DataT>
        DataKey Add(PoolId poolId, DataT&& data) {
            auto* pool = DataContext::Get().GetPool<PoolT>(poolId);
            assert(pool != nullptr && "Pool not found in DataContext");
            return Add(*pool, std::forward<DataT>(data));
        }

        bool Remove(DataKey key) {
            for (size_t i = 0; i < dataKeys.size(); ++i) {
                if (dataKeys[i].poolId == key.poolId && dataKeys[i].dataId == key.dataId) {
                    if (auto* ctx = DataContext::TryGet()) {
                        if (auto* pool = ctx->GetRawPool(key.poolId)) {
                            pool->RemoveData(key.dataId);
                        }
                    }
                    dataKeys[i] = dataKeys.back();
                    dataKeys.pop_back();
                    return true;
                }
            }
            return false;
        }

        bool Remove(PoolId poolId) {
            bool removed = false;
            for (size_t i = 0; i < dataKeys.size(); ) {
                if (dataKeys[i].poolId == poolId) {
                    if (auto* ctx = DataContext::TryGet()) {
                        if (auto* pool = ctx->GetRawPool(poolId)) {
                            pool->RemoveData(dataKeys[i].dataId);
                        }
                    }
                    dataKeys[i] = dataKeys.back();
                    dataKeys.pop_back();
                    removed = true;
                }
                else {
                    i++;
                }
            }
            return removed;
        }
    };
}