#pragma once

#include "../Models/ObjectModel.h"
#include "MonoBehaviour.h"

#include <algorithm>
#include <memory>
#include <typeindex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace World::Behaviours {
    class ObjectBehaviourModel : public Models::ObjectModelT<ObjectBehaviourModel> {
    private:
        Objects::Object* owner = nullptr;

        std::vector<std::unique_ptr<MonoBehaviour>> behaviours;

        std::unordered_map<MonoBehaviour*, std::size_t> behaviourIndexMap;
        std::unordered_map<std::type_index, std::unordered_set<std::size_t>> behavioursByType;
        std::unordered_map<std::uint32_t, std::vector<std::size_t>> sortedByMask;

        bool isAwoken = false;
        bool isStarted = false;
        bool isDestroyed = false;

        void RebuildMaskBuckets() {
            sortedByMask.clear();
            for (std::size_t i = 0; i < behaviours.size(); i++) {
                if (!behaviours[i]) continue;
                sortedByMask[behaviours[i]->GetOverriddenMask()].push_back(i);
            }
        }

        void ReindexAll() {
            behaviourIndexMap.clear();
            behavioursByType.clear();
            for (std::size_t i = 0; i < behaviours.size(); i++) {
                if (!behaviours[i]) continue;
                behaviourIndexMap[behaviours[i].get()] = i;
                behavioursByType[typeid(*behaviours[i])].insert(i);
            }
            RebuildMaskBuckets();
        }

        template<typename T>
        T* AddInternal(std::unique_ptr<T>&& behaviour) {
            if (!behaviour) return nullptr;

            behaviour->SetOwner(owner);
            T* raw = behaviour.get();

            const std::size_t index = behaviours.size();
            behaviourIndexMap[raw] = index;
            behavioursByType[typeid(T)].insert(index);
            sortedByMask[behaviour->GetOverriddenMask()].push_back(index);

            behaviours.push_back(std::move(behaviour));

            if (isAwoken && raw->Has(MonoBehaviour::BehaviourAwake)) {
                raw->OnBehaviourAwake();
            }
            if (isStarted && raw->Has(MonoBehaviour::BehaviourStart)) {
                raw->OnBehaviourStart();
            }

            return raw;
        }

        template<typename Fn>
        void InvokeForFlag(MonoBehaviour::Flags flag, Fn&& fn) {
            for (auto& [mask, indices] : sortedByMask) {
                if ((mask & flag) == 0) continue;
                for (std::size_t idx : indices) {
                    if (idx < behaviours.size() && behaviours[idx]) {
                        fn(*behaviours[idx]);
                    }
                }
            }
        }

    public:
        template<typename T, typename... Args>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        T& Add(Args&&... args) {
            auto ptr = std::make_unique<T>(std::forward<Args>(args)...);
            T* raw = AddInternal(std::move(ptr));
            return *raw;
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        T* Take(MonoBehaviour* behaviour) {
            if (!behaviour) return nullptr;
            if (behaviourIndexMap.contains(behaviour)) return static_cast<T*>(behaviour);

            std::unique_ptr<MonoBehaviour> owned(behaviour);
            return static_cast<T*>(AddInternal(std::move(owned)));
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        T* Get() noexcept {
            auto it = behavioursByType.find(typeid(T));
            if (it == behavioursByType.end() || it->second.empty()) return nullptr;
            const std::size_t index = *it->second.begin();
            return (index < behaviours.size()) ? static_cast<T*>(behaviours[index].get()) : nullptr;
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        std::vector<T*> GetAll() {
            std::vector<T*> result;
            auto it = behavioursByType.find(typeid(T));
            if (it == behavioursByType.end()) return result;

            result.reserve(it->second.size());
            for (std::size_t index : it->second) {
                if (index < behaviours.size() && behaviours[index]) {
                    result.push_back(static_cast<T*>(behaviours[index].get()));
                }
            }
            return result;
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        bool Has() const {
            auto it = behavioursByType.find(typeid(T));
            return it != behavioursByType.end() && !it->second.empty();
        }

        void Remove(MonoBehaviour* behaviour) {
            if (!behaviour || isDestroyed || behaviours.empty()) return;

            auto it = behaviourIndexMap.find(behaviour);
            if (it == behaviourIndexMap.end()) return;

            const std::size_t index = it->second;
            const std::size_t lastIndex = behaviours.size() - 1;

            if (behaviour->Has(MonoBehaviour::BehaviourDestroy)) {
                behaviour->OnBehaviourDestroy();
            }
            behaviour->SetOwner(nullptr);

            behaviourIndexMap.erase(it);

            auto typeIt = behavioursByType.find(typeid(*behaviour));
            if (typeIt != behavioursByType.end()) {
                typeIt->second.erase(index);
                if (typeIt->second.empty()) behavioursByType.erase(typeIt);
            }

            if (index != lastIndex) {
                std::swap(behaviours[index], behaviours.back());

                MonoBehaviour* moved = behaviours[index].get();
                behaviourIndexMap[moved] = index;

                std::type_index movedType = typeid(*moved);
                auto& set = behavioursByType[movedType];
                set.erase(lastIndex);
                set.insert(index);
            }

            behaviours.pop_back();

            RebuildMaskBuckets();
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        bool Remove() {
            T* target = Get<T>();
            if (!target) return false;
            Remove(static_cast<MonoBehaviour*>(target));
            return true;
        }

        void OnAttach(Objects::Object* object) override {
            owner = object;
            for (auto& b : behaviours) {
                if (b) b->SetOwner(object);
            }
        }

        void OnDetach() override {
            for (auto& b : behaviours) {
                if (b) b->SetOwner(nullptr);
            }
            owner = nullptr;
        }

        void AwakeBehaviours() {
            if (isAwoken) return;
            isAwoken = true;
            InvokeForFlag(MonoBehaviour::BehaviourAwake, [](MonoBehaviour& b) { b.OnBehaviourAwake(); });
        }

        void StartBehaviours() {
            if (isStarted) return;
            isStarted = true;
            InvokeForFlag(MonoBehaviour::BehaviourStart, [](MonoBehaviour& b) { b.OnBehaviourStart(); });
        }

        void UpdateBehaviours() {
            InvokeForFlag(MonoBehaviour::BehaviourUpdate, [](MonoBehaviour& b) { b.OnBehaviourStart(); });
        }

        void DestroyBehaviours() {
            if (isDestroyed) return;
            for (auto it = behaviours.rbegin(); it != behaviours.rend(); it++) {
                if (*it && (*it)->Has(MonoBehaviour::BehaviourDestroy)) {
                    (*it)->OnBehaviourDestroy();
                }
                if (*it) (*it)->SetOwner(nullptr);
            }
            behaviours.clear();
            behaviourIndexMap.clear();
            behavioursByType.clear();
            sortedByMask.clear();
            isDestroyed = true;
        }

        std::vector<MonoBehaviour*> GetBehaviours() {
            std::vector<MonoBehaviour*> result;
            result.reserve(behaviours.size());
            for (auto& b : behaviours) {
                if (b) result.push_back(b.get());
            }
            return result;
        }
    };
}