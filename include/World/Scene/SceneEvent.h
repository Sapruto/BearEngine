#pragma once

#include <cstdint>
#include <type_traits>

namespace World::Scene {
    class Scene;
}

namespace World::Objects {
    class Object;
}

namespace World::Scene {
    class SceneEvent {
    public:
        enum Flags : std::uint32_t {
            None = 0,
            SceneAwake = 1u << 1,
            SceneStart = 1u << 2,
            SceneUpdate = 1u << 3,
            SceneDestroy = 1u << 4,
            SceneAddObject = 1u << 5,
            SceneRemoveObject = 1u << 6,
        };

    protected:
        Scene* scene = nullptr;
        bool enabled = true;
        std::uint32_t overridden = None;

    public:
        virtual ~SceneEvent() = default;

        void SetScene(Scene* s) { scene = s; }
        Scene* GetScene() const { return scene; }

        virtual void OnAwakeScene() {}
        virtual void OnStartScene() {}
        virtual void OnUpdateScene() {}
        virtual void OnDestroyScene() {}

        virtual void OnAddObject([[maybe_unused]] Objects::Object* gameObject)  {}
        virtual void OnRemoveObject([[maybe_unused]] Objects::Object* gameObject)  {}

        bool IsEnabled() const { return enabled; }
        void SetEnabled(bool e) { enabled = e; }

        bool Has(Flags f) const { return (overridden & f) != 0; }
        std::uint32_t GetOverriddenMask() const { return overridden; }
    };

    template<typename Derived>
    class SceneEventT : public SceneEvent {
    protected:
        SceneEventT() {
            if constexpr (!std::is_same_v<
                    decltype(&Derived::OnAwakeScene),
                    decltype(&SceneEvent::OnAwakeScene)>) {
                overridden |= SceneAwake;
            }
            if constexpr (!std::is_same_v<
                    decltype(&Derived::OnStartScene),
                    decltype(&SceneEvent::OnStartScene)>) {
                overridden |= SceneStart;
            }
            if constexpr (!std::is_same_v<
                    decltype(&Derived::OnUpdateScene),
                    decltype(&SceneEvent::OnUpdateScene)>) {
                overridden |= SceneUpdate;
            }
            if constexpr (!std::is_same_v<
                    decltype(&Derived::OnDestroyScene),
                    decltype(&SceneEvent::OnDestroyScene)>) {
                overridden |= SceneDestroy;
            }
            if constexpr (!std::is_same_v<
                    decltype(&Derived::OnAddObject),
                    decltype(&SceneEvent::OnAddObject)>) {
                overridden |= SceneAddObject;
            }
            if constexpr (!std::is_same_v<
                    decltype(&Derived::OnRemoveObject),
                    decltype(&SceneEvent::OnRemoveObject)>) {
                overridden |= SceneRemoveObject;
            }
        }
    };
}