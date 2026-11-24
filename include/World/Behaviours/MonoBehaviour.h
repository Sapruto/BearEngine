#pragma once

#include "../Models/ObjectModel.h"

namespace World::Objects {
    class Object;
}

namespace World::Behaviours {
    class MonoBehaviour {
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

    protected:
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
    };

    template<typename Derived>
    class MonoBehaviourT : public MonoBehaviour {
    protected:
        MonoBehaviourT() {
            if constexpr (!std::is_same_v<
                    decltype(&Derived::OnBehaviourAwake),
                    decltype(&MonoBehaviour::OnBehaviourAwake)>) {
                overridden |= BehaviourAwake;
            }
            if constexpr (!std::is_same_v<
                    decltype(&Derived::OnBehaviourStart),
                    decltype(&MonoBehaviour::OnBehaviourStart)>) {
                overridden |= BehaviourStart;
            }
            if constexpr (!std::is_same_v<
                    decltype(&Derived::OnBehaviourUpdate),
                    decltype(&MonoBehaviour::OnBehaviourUpdate)>) {
                overridden |= BehaviourUpdate;
            }
            if constexpr (!std::is_same_v<
                    decltype(&Derived::OnBehaviourDestroy),
                    decltype(&MonoBehaviour::OnBehaviourDestroy)>) {
                overridden |= BehaviourDestroy;
            }
        }
    };
}