#pragma once

#include "../Models/ObjectModel.h"
#include "General/Ordering/Ordering.h"
#include "MonoBehaviour.h"

#include <algorithm>
#include <cassert>
#include <memory>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace World::Behaviours {
    class ObjectBehaviourModel : public Models::ObjectModelT<ObjectBehaviourModel> {
    private:
        enum class LifeState : std::uint8_t {
            CREATED = 0,
            AWOKEN  = 1,
            STARTED = 2
        };

        Objects::Object* owner = nullptr;

        std::vector<std::unique_ptr<MonoBehaviour>> behaviours;

        General::Ordering::Ordering<BehaviourId> ordering;
        
        mutable std::vector<std::size_t> orderIndices;
        mutable bool isDirtyOrder = false;

        std::unordered_map<MonoBehaviour*, std::size_t> behaviourIndexMap;
        std::unordered_map<BehaviourTypeId, std::unordered_set<std::size_t>> behavioursByType;

        std::uint32_t combinedMask = MonoBehaviour::None;

        LifeState lifeState = LifeState::CREATED;
        bool isDestroyed = false;
        bool isIterating = false;

        bool isDirtyMask = false;
        bool hasPendingRemovals = false;

        static constexpr bool AtLeast(LifeState current, LifeState threshold) noexcept {
            return static_cast<std::uint8_t>(current) >= static_cast<std::uint8_t>(threshold);
        }

        bool HasCustomOrdering() const noexcept {
            const auto& cfg = ordering.GetConfig();
            return !cfg.order.empty() || cfg.missingPolicy != General::Ordering::MissingPolicy::AppendAtEnd;
        }

        void EnsureOrder() const {
            if (!isDirtyOrder) return;
            if (!HasCustomOrdering()) {
                orderIndices.clear();
            }
            else {
                orderIndices = ordering.BuildPermutation(behaviours);
            }
            isDirtyOrder = false;
        }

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

        void RemoveImmediate(MonoBehaviour* behaviour, bool callDestroy = true) {
            if (!behaviour || isDestroyed || behaviours.empty()) return;

            auto it = behaviourIndexMap.find(behaviour);
            if (it == behaviourIndexMap.end()) return;

            const std::size_t index = it->second;
            const std::size_t lastIndex = behaviours.size() - 1;

            behaviourIndexMap.erase(it);
            UnregisterTypeIndex(behaviour->GetId(), index);

            if (callDestroy && behaviour->Has(MonoBehaviour::BehaviourDestroy) && !isDestroyed) {
                const bool wasIterating = isIterating;
                isIterating = true;
                behaviour->OnBehaviourDestroy();
                isIterating = wasIterating;
            }
            behaviour->SetOwner(nullptr);

            if (index != lastIndex) {
                behaviours[index] = std::move(behaviours[lastIndex]);
                MonoBehaviour* moved = behaviours[index].get();
                behaviourIndexMap[moved] = index;
                UnregisterTypeIndex(moved->GetId(), lastIndex);
                RegisterTypeIndex(moved->GetId(), index);
            }
            behaviours.pop_back();

            isDirtyOrder = true;
            isDirtyMask = true;
        }

        void FlushPendingRemoves() {
            if (!hasPendingRemovals) return;
            hasPendingRemovals = false;

            const bool wasIterating = isIterating;
            isIterating = true;

            for (std::size_t i = behaviours.size(); i-- > 0; ) {
                MonoBehaviour* b = behaviours[i].get();
                if (b && b->IsPendingRemoval() && b->Has(MonoBehaviour::BehaviourDestroy)) {
                    if (!isDestroyed) b->OnBehaviourDestroy();
                }
            }

            for (std::size_t i = behaviours.size(); i-- > 0; ) {
                MonoBehaviour* b = behaviours[i].get();
                if (b && b->IsPendingRemoval()) {
                    RemoveImmediate(b, false);
                }
            }

            isIterating = wasIterating;
            if (!isIterating && hasPendingRemovals) {
                FlushPendingRemoves();
            }
        }

        template<typename T>
        T* AddInternal(std::unique_ptr<T>&& behaviour) {
            if (!behaviour || isDestroyed) return nullptr;

            behaviour->SetOwner(owner);
            T* raw = behaviour.get();
            MonoBehaviour* basePtr = static_cast<MonoBehaviour*>(raw);

            const std::size_t index = behaviours.size();
            behaviourIndexMap[basePtr] = index;

            RegisterTypeIndex(basePtr->GetId(), index);
            combinedMask |= basePtr->GetOverriddenMask();

            behaviours.push_back(std::move(behaviour));
            isDirtyOrder = true;

            if (AtLeast(lifeState, LifeState::AWOKEN) && basePtr->Has(MonoBehaviour::BehaviourAwake)) {
                basePtr->OnBehaviourAwake();
            }
            if (AtLeast(lifeState, LifeState::STARTED) && basePtr->Has(MonoBehaviour::BehaviourStart)) {
                basePtr->OnBehaviourStart();
            }

            return raw;
        }

        template<typename Fn>
        void InvokeForFlag(MonoBehaviour::Flags flag, Fn&& fn) {
            RebuildCombinedMask();
            if ((combinedMask & flag) == 0) return;

            EnsureOrder();

            const bool wasIterating = isIterating;
            isIterating = true;

            if (!HasCustomOrdering()) {
                const std::size_t count = behaviours.size();
                for (std::size_t i = 0; i < count; i++) {
                    MonoBehaviour* b = behaviours[i].get();
                    if (b && !b->IsPendingRemoval() && b->Has(flag)) {
                        fn(*b);
                    }
                }
            }
            else {
                const std::size_t count = orderIndices.size();
                for (std::size_t i = 0; i < count; i++) {
                    const std::size_t index = orderIndices[i];
                    if (index >= behaviours.size()) continue;
                    MonoBehaviour* b = behaviours[index].get();
                    if (b && !b->IsPendingRemoval() && b->Has(flag)) {
                        fn(*b);
                    }
                }
            }

            isIterating = wasIterating;
            if (!isIterating) {
                FlushPendingRemoves();
            }
        }

        template<typename T, typename Pred>
        std::vector<T*> CollectMatching(Pred&& pred) const {
            EnsureOrder();
            std::vector<T*> result;
            result.reserve(behaviours.size());

            if (!HasCustomOrdering()) {
                for (const auto& b : behaviours) {
                    if (!b) continue;
                    MonoBehaviour* candidate = b.get();
                    if (!candidate->IsPendingRemoval() && pred(*candidate)) {
                        result.push_back(static_cast<T*>(candidate));
                    }
                }
            }
            else {
                for (std::size_t index : orderIndices) {
                    if (index >= behaviours.size() || !behaviours[index]) continue;
                    MonoBehaviour* candidate = behaviours[index].get();
                    if (!candidate->IsPendingRemoval() && pred(*candidate)) {
                        result.push_back(static_cast<T*>(candidate));
                    }
                }
            }
            return result;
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
            if (!raw) {
                assert(false && "Add called on destroyed ObjectBehaviourModel");
                throw std::runtime_error("Try Add MonoBehaviour when Behaviours is destroyed");
            }
            return *raw;
        }

        template<typename T = MonoBehaviour>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        T* Take(MonoBehaviour* behaviour) {
            if (!behaviour || isDestroyed) return nullptr;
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
                    if (!candidate->IsPendingRemoval()) {
                        return static_cast<T*>(candidate);
                    }
                }
            }
            return nullptr;
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        std::vector<T*> GetAll() const {
            constexpr BehaviourTypeId targetId = BehaviourType<T>().id;
            return CollectMatching<T>([targetId](const MonoBehaviour& b) {
                return b.GetId().IsA(targetId);
            });
        }

        std::vector<MonoBehaviour*> GetAll(BehaviourTypeId targetId) const {
            return CollectMatching<MonoBehaviour>([targetId](const MonoBehaviour& b) {
                return b.GetId().IsA(targetId);
            });
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        bool Has() const noexcept {
            return Get<T>() != nullptr;
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        T* GetExact() const noexcept {
            constexpr BehaviourTypeId targetId = BehaviourType<T>().id;
            auto it = behavioursByType.find(targetId);
            if (it == behavioursByType.end()) return nullptr;

            for (std::size_t index : it->second) {
                if (index < behaviours.size() && behaviours[index]) {
                    MonoBehaviour* candidate = behaviours[index].get();
                    if (!candidate->IsPendingRemoval() && candidate->GetId().id == targetId) {
                        return static_cast<T*>(candidate);
                    }
                }
            }
            return nullptr;
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        std::vector<T*> GetAllExact() const {
            constexpr BehaviourTypeId targetId = BehaviourType<T>().id;
            return CollectMatching<T>([targetId](const MonoBehaviour& b) {
                return b.GetId().id == targetId;
            });
        }

        std::vector<MonoBehaviour*> GetAllExact(BehaviourTypeId targetId) const {
            return CollectMatching<MonoBehaviour>([targetId](const MonoBehaviour& b) {
                return b.GetId().id == targetId;
            });
        }

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        bool HasExact() const noexcept {
            return GetExact<T>() != nullptr;
        }

        std::vector<MonoBehaviour*> GetBehaviours() const {
            return CollectMatching<MonoBehaviour>([](const MonoBehaviour&) {
                return true;
            });
        }

        void Remove(MonoBehaviour* behaviour) {
            if (!behaviour || isDestroyed || behaviours.empty()) return;
            if (!behaviourIndexMap.contains(behaviour)) return;

            if (isIterating) {
                if (!behaviour->IsPendingRemoval()) {
                    behaviour->MarkPendingRemoval();
                    hasPendingRemovals = true;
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

        template<typename T>
            requires (std::is_base_of_v<MonoBehaviour, T>)
        bool RemoveExact() {
            T* target = GetExact<T>();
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
            if (AtLeast(lifeState, LifeState::AWOKEN)) return;
            lifeState = LifeState::AWOKEN;
            isDestroyed = false;
            InvokeForFlag(MonoBehaviour::BehaviourAwake, [](MonoBehaviour& b) { b.OnBehaviourAwake(); });
        }

        void StartBehaviours() {
            if (isDestroyed || AtLeast(lifeState, LifeState::STARTED)) return;
            lifeState = LifeState::STARTED;
            InvokeForFlag(MonoBehaviour::BehaviourStart, [](MonoBehaviour& b) { b.OnBehaviourStart(); });
        }

        void UpdateBehaviours() {
            if (isDestroyed || !AtLeast(lifeState, LifeState::STARTED)) return;
            InvokeForFlag(MonoBehaviour::BehaviourUpdate, [](MonoBehaviour& b) { b.OnBehaviourUpdate(); });
        }

        void DestroyBehaviours() {
            if (isDestroyed) return;
            InvokeForFlag(MonoBehaviour::BehaviourDestroy, [](MonoBehaviour& b) { b.OnBehaviourDestroy(); });
            isDestroyed = true;
            lifeState = LifeState::CREATED;
        }

        void SetOrdering(General::Ordering::OrderingConfig<BehaviourId> config) {
            ordering.SetConfig(std::move(config));
            isDirtyOrder = true;
        }

        void AddOrder(BehaviourId identifier) {
            ordering.AddOrder(identifier);
            isDirtyOrder = true;
        }

        bool RemoveOrder(const BehaviourId& identifier) {
            if (!ordering.RemoveOrder(identifier)) return false;
            isDirtyOrder = true;
            return true;
        }

        const General::Ordering::OrderingConfig<BehaviourId>& GetOrdering() const {
            return ordering.GetConfig();
        }
    };
}