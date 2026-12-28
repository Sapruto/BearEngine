#pragma once

#include "IDataPool.h"
#include "General/TypeGeneration/TypeId.h"

#include <cassert>
#include <unordered_map>

namespace World::Data {
    class DataContextImpl {
    private:
        struct Entry {
            IDataPool* pool = nullptr;
            General::Typing::TypeId typeId = General::Typing::TypeId{};

            Entry() = default;
            Entry(IDataPool* pool_, General::Typing::TypeId typeId_) : typeId(typeId_) {
                pool = pool_;
            }
        };

        std::unordered_map<PoolId, Entry> entries;

    public:
        DataContextImpl() = default;
        ~DataContextImpl() = default;

        template<typename DataPoolT>
            requires (std::is_base_of_v<IDataPool, DataPoolT>)
        DataPoolT* AddPool(DataPoolT* pool) {
            entries.insert_or_assign(pool->GetPoolId(), Entry(pool, General::Typing::GetTypeId<DataPoolT>()));
            return pool;
        }

        template<typename DataPoolT>
            requires (std::is_base_of_v<IDataPool, DataPoolT>)
        DataPoolT* GetPool(PoolId id) {
            auto it = entries.find(id);
            if (it == entries.end()) return nullptr;

            auto& entry = it->second;
            if (General::Typing::GetTypeId<DataPoolT>() == entry.typeId) {
                return static_cast<DataPoolT*>(entry.pool);
            }
            return nullptr;
        }

        IDataPool* GetRawPool(PoolId id) {
            auto it = entries.find(id);
            return (it != entries.end()) ? it->second.pool : nullptr;
        }

        void RemovePool(PoolId id) {
            entries.erase(id);
        }
    };

    class DataContext {
    private:
        inline static thread_local DataContextImpl* current = nullptr;

    public:
        class [[nodiscard]] Scope {
        private:
            DataContextImpl* previous;

        public:
            explicit Scope(DataContextImpl* impl) noexcept : previous(current) {
                current = impl;
            }

            ~Scope() noexcept {
                current = previous;
            }

            Scope(const Scope&) = delete;
            Scope& operator=(const Scope&) = delete;
            Scope(Scope&&) = delete;
            Scope& operator=(Scope&&) = delete;
        };

        [[nodiscard]] static DataContextImpl* TryGet() noexcept {
            return current;
        }

        [[nodiscard]] static DataContextImpl& Get() noexcept {
            assert(current != nullptr && "DataContext is not set in this thread");
            return *current;
        }
    };
}