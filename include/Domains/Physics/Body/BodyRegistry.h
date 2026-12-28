#pragma once

#include "World/Data/DataPool.h"
#include "World/Data/Types.h"
#include "General/TypeGeneration/TypeId.h"

#include "PhysicalBody.h"

#include <vector>
#include <unordered_map>
#include <algorithm>

namespace Physic {
    class PhysicDomain;
}

namespace Physic::Body {
    class BodyPool : public World::Data::DataPool<PhysicalBody> {
    private:
        friend class BodyRegistry;
    };

    class BodyRegistry {
    private:
        BodyPool pool;
        std::unordered_map<General::Typing::TypeId, std::vector<World::Data::DataId>> featureTypeToBodies;
        std::unordered_map<BodyId, World::Data::DataId> bodyIdToDataId;

        void Register(World::Data::DataId dataId, PhysicalBody* body) {
            if (!body) return;
            bodyIdToDataId[body->GetId()] = dataId;

            for (const auto& [typeId, featurePtr] : body->GetTypeToFeatures()) {
                if (!featurePtr) continue;
                featureTypeToBodies[typeId].push_back(dataId);
            }
        }

        void Unregister(World::Data::DataId dataId, PhysicalBody* body) {
            if (!body) return;
            bodyIdToDataId.erase(body->GetId());

            for (auto& [typeId, ids] : featureTypeToBodies) {
                ids.erase(std::remove(ids.begin(), ids.end(), dataId), ids.end());
            }
        }

        void Clear() {
            pool = BodyPool{};
            featureTypeToBodies.clear();
            bodyIdToDataId.clear();
        }

        friend class ::Physic::PhysicDomain;

    public:
        BodyRegistry() = default;

        PhysicalBody* GetBody(BodyId id) {
            auto it = bodyIdToDataId.find(id);
            if (it == bodyIdToDataId.end()) return nullptr;
            return pool.GetDataPtr(it->second);
        }

        const PhysicalBody* GetBody(BodyId id) const {
            auto it = bodyIdToDataId.find(id);
            if (it == bodyIdToDataId.end()) return nullptr;
            return pool.GetDataPtrConst(it->second);
        }

        bool Contains(BodyId id) const {
            return bodyIdToDataId.find(id) != bodyIdToDataId.end();
        }

        template<typename T>
        const std::vector<PhysicalBody*>& GetBodyWithFeature() {
            static std::vector<PhysicalBody*> empty;
            const auto typeId = General::Typing::GetTypeId<T>();
            auto it = featureTypeToBodies.find(typeId);
            if (it == featureTypeToBodies.end()) return empty;

            std::vector<PhysicalBody*> result;
            result.reserve(it->second.size());
            for (const auto dataId : it->second) {
                if (auto* body = pool.GetDataPtr(dataId)) {
                    result.push_back(body);
                }
            }
            static thread_local std::vector<PhysicalBody*> cached;
            cached = std::move(result);
            return cached;
        }

        template<class... Args>
        std::vector<PhysicalBody*> GetBodyWithFeatures() const {
            std::vector<const std::vector<World::Data::DataId>*> lists;
            lists.reserve(sizeof...(Args));

            auto addList = [&](General::Typing::TypeId typeId) {
                auto it = featureTypeToBodies.find(typeId);
                if (it != featureTypeToBodies.end()) {
                    lists.push_back(&it->second);
                }
            };
            (addList(General::Typing::GetTypeId<Args>()), ...);

            if (lists.empty()) {
                std::vector<PhysicalBody*> result;
                result.reserve(pool.GetAllData().size());
                for (const auto id : pool.GetAllIds()) {
                    if (auto* b = pool.GetDataPtrConst(id)) {
                        result.push_back(const_cast<PhysicalBody*>(b));
                    }
                }
                return result;
            }

            auto* smallest = *std::min_element(lists.begin(), lists.end(),
                [](auto* a, auto* b) { return a->size() < b->size(); });

            std::vector<PhysicalBody*> result;
            for (const auto dataId : *smallest) {
                bool ok = true;
                for (auto* list : lists) {
                    if (list == smallest) continue;
                    if (std::find(list->begin(), list->end(), dataId) == list->end()) {
                        ok = false;
                        break;
                    }
                }
                if (ok) {
                    if (auto* b = pool.GetDataPtrConst(dataId)) {
                        result.push_back(const_cast<PhysicalBody*>(b));
                    }
                }
            }
            return result;
        }

        std::vector<PhysicalBody>& GetAllBodies() {
            return const_cast<std::vector<PhysicalBody>&>(pool.GetAllData());
        }

        const std::vector<PhysicalBody>& GetAllBodies() const {
            return pool.GetAllData();
        }

        std::size_t GetBodyCount() const {
            return pool.GetAllData().size();
        }

        World::Data::DataId RegisterBody(PhysicalBody body) {
            const auto dataId = pool.AddData(std::move(body));
            Register(dataId, pool.GetDataPtr(dataId));
            return dataId;
        }

        bool UnregisterBody(BodyId id) {
            auto it = bodyIdToDataId.find(id);
            if (it == bodyIdToDataId.end()) return false;
            const auto dataId = it->second;
            Unregister(dataId, pool.GetDataPtr(dataId));
            return pool.RemoveData(dataId);
        }

        void ClearAll() {
            Clear();
        }
    };
}