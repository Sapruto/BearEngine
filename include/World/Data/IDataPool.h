#pragma once

#include "Types.h"
#include "DataTag.h"

#include <atomic>
#include <concepts>

namespace World::Data {
    template<typename T>
    concept PoolData =
        std::is_base_of_v<DataTag, T> &&
        std::is_object_v<T> &&
        !std::is_abstract_v<T> &&
        std::move_constructible<T> &&
        std::destructible<T>;
    
    class IDataPool {
    private:
        PoolId id = PoolId();
        inline static std::atomic<PoolId> nextId{0};

    public:
        IDataPool() : id(nextId.fetch_add(1)) {}
        virtual ~IDataPool() = default;

        virtual bool RemoveData(DataId dataId) = 0;

        PoolId GetPoolId() const { return id; }
    };
}