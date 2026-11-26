#pragma once

#include "../Models/ObjectModel.h"
#include "MonoBehaviour.h"

#include <algorithm>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace World::Behaviours {
    //TODO1 добавить некоторый лист в котором будет определятся порядок выполнения всех MonoBehaviour пока детерменизма НЕТУ для ускорения Remove в несколько сотен раз.
    //? TODO2 [26.11.2026 21:25 сделано возможно] сделать инжект систем из Application в доменные системы и в behaviours по умному
    //TODO3 реализовать абстрактную, супер крутую систему управления порядком выполнения чего либо, чтобы у нас был реестр чего либо и там мы меняли порядок либо в зависимости от того что говорит нам объект(если в юзерской настройки не известно ничего), либо в зависимости от того что настроил нам юзер
    //TODO4 пофиксить World тесты там какие то названия и тд но это пофек и по желанию.
    class ObjectBehaviourModel : public Models::ObjectModelT<ObjectBehaviourModel> {
    private:
        Objects::Object* owner = nullptr;

        std::vector<std::unique_ptr<MonoBehaviour>> behaviours;

        std::unordered_map<MonoBehaviour*, std::size_t> behaviourIndexMap;
        std::unordered_map<BehaviourTypeId, std::unordered_set<std::size_t>> behavioursByType;
        std::vector<MonoBehaviour*> pendingRemove;

        std::uint32_t combinedMask = MonoBehaviour::None;

        bool isAwoken = false;
        bool isStarted = false;
        bool isDestroyed = false;
        bool isIterating = false;

        bool isDirtyMask = false;

        void RegisterTypeIndex(const BehaviourId& bId, std::size_t index) {
            behavioursByType[bId.id].insert(index);
            for (BehaviourTypeId parentId : bId.parents) {
                behavioursByType[parentId].insert(index);
            }
        }

        void UnregisterTypeIndex(const BehaviourId& bId, std::size_t index) {
            auto removeFromBucket = [this, index](BehaviourTypeId typeId) {
                auto typeIt = behavioursByType.find(typeId);
                if (typeIt != behavioursByType.end()) {
                    typeIt->second.erase(index);
                    if (typeIt->second.empty()) {
                        behavioursByType.erase(typeIt);
                    }
                }
            };

            removeFromBucket(bId.id);
            for (BehaviourTypeId parentId : bId.parents) {
                removeFromBucket(parentId);
            }
        }

        void RebuildCombinedMask() noexcept {
            if (!isDirtyMask) return;
            combinedMask = MonoBehaviour::None;
            for (const auto& b : behaviours) {
                if (b) {
                    combinedMask |= b->GetOverriddenMask();
                }
            }
            isDirtyMask = false;
        }

        void RemoveImmediate(MonoBehaviour* behaviour) {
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
            UnregisterTypeIndex(behaviour->GetId(), index);

            if (index != lastIndex) {
                behaviours[index] = std::move(behaviours[lastIndex]);
                MonoBehaviour* moved = behaviours[index].get();
                behaviourIndexMap[moved] = index;
                UnregisterTypeIndex(moved->GetId(), lastIndex);
                RegisterTypeIndex(moved->GetId(), index);
            }
            behaviours.pop_back();

            isDirtyMask = true;
        }

        void FlushPendingRemoves() {
            if (pendingRemove.empty() || isDestroyed) return;

            std::vector<MonoBehaviour*> toRemove;
            toRemove.swap(pendingRemove);

            for (MonoBehaviour* target : toRemove) {
                RemoveImmediate(target);
            }
        }

        bool IsPendingRemoval(MonoBehaviour* behaviour) const noexcept {
            return std::find(pendingRemove.begin(), pendingRemove.end(), behaviour) != pendingRemove.end();
        }

        template<typename T>
        T* AddInternal(std::unique_ptr<T>&& behaviour) {
            if (!behaviour) return nullptr;

            behaviour->SetOwner(owner);
            T* raw = behaviour.get();
            MonoBehaviour* basePtr = static_cast<MonoBehaviour*>(raw);

            const std::size_t index = behaviours.size();
            behaviourIndexMap[basePtr] = index;

            RegisterTypeIndex(basePtr->GetId(), index);
            combinedMask |= basePtr->GetOverriddenMask();

            behaviours.push_back(std::move(behaviour));

            if (isAwoken && basePtr->Has(MonoBehaviour::BehaviourAwake)) {
                basePtr->OnBehaviourAwake();
            }
            if (isStarted && basePtr->Has(MonoBehaviour::BehaviourStart)) {
                basePtr->OnBehaviourStart();
            }

            return raw;
        }

        template<typename Fn>
        void InvokeForFlag(MonoBehaviour::Flags flag, Fn&& fn) {
            RebuildCombinedMask();
            if ((combinedMask & flag) == 0) return;

            const bool wasIterating = isIterating;
            isIterating = true;

            for (std::size_t i = 0; i < behaviours.size(); i++) {
                MonoBehaviour* b = behaviours[i].get();
                if (b && !IsPendingRemoval(b) && b->Has(flag)) {
                    fn(*b);
                }
            }

            isIterating = wasIterating;
            if (!isIterating) {
                FlushPendingRemoves();
            }
        }

    public:
        ObjectBehaviourModel() = default;
        ~ObjectBehaviourModel() {
            if (!isDestroyed) {
                DestroyBehaviours();
            }
        }

        template<typename T, typename... Args>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        T& Add(Args&&... args) {
            auto ptr = std::make_unique<T>(std::forward<Args>(args)...);
            T* raw = AddInternal(std::move(ptr));
            return *raw;
        }

        template<typename T = MonoBehaviour>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        T* Take(MonoBehaviour* behaviour) {
            if (!behaviour) return nullptr;
            if (behaviourIndexMap.contains(behaviour)) return static_cast<T*>(behaviour);

            std::unique_ptr<MonoBehaviour> owned(behaviour);
            MonoBehaviour* added = AddInternal(std::move(owned));
            return static_cast<T*>(added);
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        T* Get() const noexcept {
            constexpr BehaviourTypeId targetId = BehaviourType<T>().id;
            auto it = behavioursByType.find(targetId);
            if (it == behavioursByType.end()) return nullptr;

            for (std::size_t index : it->second) {
                if (index < behaviours.size() && behaviours[index]) {
                    MonoBehaviour* candidate = behaviours[index].get();
                    if (!IsPendingRemoval(candidate) && candidate->GetId().id == targetId) {
                        return static_cast<T*>(candidate);
                    }
                }
            }
            return nullptr;
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        std::vector<T*> GetAll() const {
            std::vector<T*> result;
            constexpr BehaviourTypeId targetId = BehaviourType<T>().id;
            auto it = behavioursByType.find(targetId);
            if (it == behavioursByType.end()) return result;

            result.reserve(it->second.size());
            for (std::size_t index : it->second) {
                if (index < behaviours.size() && behaviours[index]) {
                    MonoBehaviour* candidate = behaviours[index].get();
                    if (!IsPendingRemoval(candidate) && candidate->GetId().id == targetId) {
                        result.push_back(static_cast<T*>(candidate));
                    }
                }
            }
            return result;
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        bool Has() const {
            constexpr BehaviourTypeId targetId = BehaviourType<T>().id;
            auto it = behavioursByType.find(targetId);
            if (it == behavioursByType.end()) return false;

            for (std::size_t index : it->second) {
                if (index < behaviours.size() && behaviours[index] && !IsPendingRemoval(behaviours[index].get())) {
                    return true;
                }
            }
            return false;
        }

        void Remove(MonoBehaviour* behaviour) {
            if (!behaviour || isDestroyed || behaviours.empty()) return;
            if (!behaviourIndexMap.contains(behaviour)) return;

            if (isIterating) {
                if (!IsPendingRemoval(behaviour)) {
                    pendingRemove.push_back(behaviour);
                }
                return;
            }

            RemoveImmediate(behaviour);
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
            InvokeForFlag(MonoBehaviour::BehaviourUpdate, [](MonoBehaviour& b) { b.OnBehaviourUpdate(); });
        }

        void DestroyBehaviours() {
            if (isDestroyed) return;
            pendingRemove.clear();

            for (auto it = behaviours.rbegin(); it != behaviours.rend(); it++) {
                if (*it && (*it)->Has(MonoBehaviour::BehaviourDestroy)) {
                    (*it)->OnBehaviourDestroy();
                }
                if (*it) (*it)->SetOwner(nullptr);
            }
            behaviours.clear();
            behaviourIndexMap.clear();
            behavioursByType.clear();
            combinedMask = MonoBehaviour::None;
            isDestroyed = true;
        }

        std::vector<MonoBehaviour*> GetBehaviours() {
            std::vector<MonoBehaviour*> result;
            result.reserve(behaviours.size());
            for (auto& b : behaviours) {
                if (b && !IsPendingRemoval(b.get())) result.push_back(b.get());
            }
            return result;
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        std::vector<T*> GetAllOfType() const {
            std::vector<T*> result;
            constexpr BehaviourTypeId targetId = BehaviourType<T>().id;
            auto it = behavioursByType.find(targetId);
            if (it == behavioursByType.end()) return result;

            result.reserve(it->second.size());
            for (std::size_t index : it->second) {
                if (index < behaviours.size() && behaviours[index] && !IsPendingRemoval(behaviours[index].get())) {
                    result.push_back(static_cast<T*>(behaviours[index].get()));
                }
            }
            return result;
        }

        std::vector<MonoBehaviour*> GetAllOfType(BehaviourTypeId targetId) const {
            std::vector<MonoBehaviour*> result;
            auto it = behavioursByType.find(targetId);
            if (it == behavioursByType.end()) return result;

            result.reserve(it->second.size());
            for (std::size_t index : it->second) {
                if (index < behaviours.size() && behaviours[index] && !IsPendingRemoval(behaviours[index].get())) {
                    result.push_back(behaviours[index].get());
                }
            }
            return result;
        }
    };
}