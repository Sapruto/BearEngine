#pragma once

#include "Types.h"
#include "DataTag.h"
#include "DataContainer.h"

#include <atomic>
#include <vector>
#include <utility>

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

    template<PoolData DataT>
    class DataPool : public IDataPool {
    private:
        struct Slot {
            GenOrIndex denseIndex = 0;
            GenOrIndex generation = 1;
            bool isAlive = false;
        };

        std::vector<GenOrIndex> denseToSlot;
        std::vector<Slot> slots;
        std::vector<GenOrIndex> freeIndices;

    protected:
        std::vector<DataT> allData;

        DataT* GetDataPtr(DataId id) {
            const GenOrIndex slotIdx = GetIndex(id);
            const GenOrIndex gen = GetGen(id);

            if (slotIdx >= slots.size()) return nullptr;

            const Slot& slot = slots[slotIdx];
            if (!slot.isAlive || slot.generation != gen) return nullptr;

            return &allData[slot.denseIndex];
        }

        const DataT* GetDataPtrConst(DataId id) const {
            const GenOrIndex slotIdx = GetIndex(id);
            const GenOrIndex gen = GetGen(id);

            if (slotIdx >= slots.size()) return nullptr;

            const Slot& slot = slots[slotIdx];
            if (!slot.isAlive || slot.generation != gen) return nullptr;

            return &allData[slot.denseIndex];
        }

        DataT* GetDataPtr(const DataContainer& container) {
            const PoolId myPoolId = GetPoolId();
            for (const DataKey& key : container.dataIds) {
                if (key.poolId == myPoolId) {
                    return GetDataPtr(key.dataId);
                }
            }
            return nullptr;
        }

        const DataT* GetDataPtrConst(const DataContainer& container) const {
            const PoolId myPoolId = GetPoolId();
            for (const DataKey& key : container.dataIds) {
                if (key.poolId == myPoolId) {
                    return GetDataPtr(key.dataId);
                }
            }
            return nullptr;
        }

    public:
        DataPool() = default;
        ~DataPool() = default;

        DataId AddData(DataT data) {
            GenOrIndex slotIndex = 0;

            if (!freeIndices.empty()) {
                slotIndex = freeIndices.back();
                freeIndices.pop_back();
            }
            else {
                slotIndex = static_cast<GenOrIndex>(slots.size());
                slots.emplace_back();
            }

            const GenOrIndex denseIdx = static_cast<GenOrIndex>(allData.size());
            allData.push_back(std::move(data));
            denseToSlot.push_back(slotIndex);

            Slot& slot = slots[slotIndex];
            slot.denseIndex = denseIdx;
            slot.isAlive = true;

            return MakeDataId(slotIndex, slot.generation);
        }

        bool RemoveData(DataId id) override {
            const GenOrIndex slotIdx = GetIndex(id);
            const GenOrIndex gen = GetGen(id);

            if (slotIdx >= slots.size()) return false;

            Slot& slotToRemove = slots[slotIdx];
            if (!slotToRemove.isAlive || slotToRemove.generation != gen) return false;

            const GenOrIndex denseIdxToRemove = slotToRemove.denseIndex;
            const GenOrIndex lastDenseIdx = static_cast<GenOrIndex>(allData.size() - 1);

            if (denseIdxToRemove != lastDenseIdx) {
                const GenOrIndex movedSlotIdx = denseToSlot[lastDenseIdx];

                allData[denseIdxToRemove] = std::move(allData[lastDenseIdx]);
                denseToSlot[denseIdxToRemove] = movedSlotIdx;
                slots[movedSlotIdx].denseIndex = denseIdxToRemove;
            }

            allData.pop_back();
            denseToSlot.pop_back();

            slotToRemove.isAlive = false;
            slotToRemove.generation++;
            if (slotToRemove.generation == 0) slotToRemove.generation = 1;

            freeIndices.push_back(slotIdx);
            return true;
        }

        const std::vector<DataT>& GetAllData() const {
            return allData;
        }

        std::vector<DataId> GetAllIds() const {
            std::vector<DataId> ids;
            ids.reserve(denseToSlot.size());

            for (const GenOrIndex slotIdx : denseToSlot) {
                ids.push_back(MakeDataId(slotIdx, slots[slotIdx].generation));
            }

            return ids;
        }

        template<typename Fn>
        void ForEach(Fn&& fn) {
            for (size_t i = 0; i < allData.size(); ++i) {
                const GenOrIndex slotIdx = denseToSlot[i];
                fn(allData[i], MakeDataId(slotIdx, slots[slotIdx].generation));
            }
        }

        template<typename Fn>
        void ForEach(Fn&& fn) const {
            for (size_t i = 0; i < allData.size(); ++i) {
                const GenOrIndex slotIdx = denseToSlot[i];
                fn(std::as_const(allData[i]), MakeDataId(slotIdx, slots[slotIdx].generation));
            }
        }

        template<typename Fn>
        void ForEachWithId(Fn&& fn) {
            for (size_t i = 0; i < allData.size(); ++i) {
                const GenOrIndex slotIdx = denseToSlot[i];
                fn(MakeDataId(slotIdx, slots[slotIdx].generation), allData[i]);
            }
        }

        template<typename Fn>
        void ForEachWithId(Fn&& fn) const {
            for (size_t i = 0; i < allData.size(); ++i) {
                const GenOrIndex slotIdx = denseToSlot[i];
                fn(MakeDataId(slotIdx, slots[slotIdx].generation), std::as_const(allData[i]));
            }
        }
    };
}