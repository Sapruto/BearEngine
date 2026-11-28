#pragma once

#include "../Models/ObjectModel.h"
#include "General/Ordering/Orderable.h"
#include "World/Behaviours/BehaviourTraits.h"

namespace World::Objects {
    class Object;
}

namespace World::Behaviours {
    class MonoBehaviour : public General::Ordering::Orderable<BehaviourId> {
    public:
        enum Flags : std::uint32_t {
            None = 0,
            BehaviourAwake = 1u << 0,
            BehaviourStart = 1u << 1,
            BehaviourUpdate = 1u << 2,
            BehaviourDestroy = 1u << 3,
        };

    private:
        Objects::Object* owner;

        bool isPendingRemoval = false;

    protected:
        BehaviourId id{};
        std::uint32_t overridden = None;

    public:
        virtual ~MonoBehaviour() = default;

        void SetOwner(Objects::Object* object) { owner = object; }
        Objects::Object* GetOwner() const { return owner; }

        virtual void OnBehaviourAwake() {}
        virtual void OnBehaviourStart() {}
        virtual void OnBehaviourUpdate() {}
        virtual void OnBehaviourDestroy() {}

        bool Has(Flags f) const { return (overridden & f) != 0; }
        std::uint32_t GetOverriddenMask() const { return overridden; }
        BehaviourId GetId() const noexcept { return id; }

        void MarkPendingRemoval() noexcept { isPendingRemoval = true; }
        bool IsPendingRemoval() const noexcept { return isPendingRemoval; }
    };

    template<typename Derived, typename Base = MonoBehaviour>
    class MonoBehaviourT : public Base {
        static_assert(std::is_base_of_v<MonoBehaviour, Base>, "Base must derive from MonoBehaviour");
        
    protected:
        MonoBehaviourT() {
            if constexpr (!std::is_same_v<
                decltype(&Derived::OnBehaviourAwake),
                decltype(&MonoBehaviour::OnBehaviourAwake)>) {
                this->overridden |= MonoBehaviour::BehaviourAwake;
            }
            if constexpr (!std::is_same_v<
                    decltype(&Derived::OnBehaviourStart),
                    decltype(&MonoBehaviour::OnBehaviourStart)>) {
                this->overridden |= MonoBehaviour::BehaviourStart;
            }
            if constexpr (!std::is_same_v<
                decltype(&Derived::OnBehaviourUpdate),
                decltype(&MonoBehaviour::OnBehaviourUpdate)>) {
                this->overridden |= MonoBehaviour::BehaviourUpdate;
            }
            if constexpr (!std::is_same_v<
                decltype(&Derived::OnBehaviourDestroy),
                decltype(&MonoBehaviour::OnBehaviourDestroy)>) {
                this->overridden |= MonoBehaviour::BehaviourDestroy;
            }

            this->id = StaticBehaviourId();
        }
    
    public:
        static constexpr BehaviourId StaticBehaviourId() noexcept {
            if constexpr (std::is_same_v<Base, MonoBehaviour>) {
                return Detail::BehaviourStorage<Derived>::Get();
            }
            else {
                return Detail::BehaviourStorage<Derived, Base>::Get();
            }
        }

        BehaviourId GetIdentifier() const override {
            return Derived::StaticBehaviourId();
        }
    };
}