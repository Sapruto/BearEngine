#pragma once

#include "../../Parsing/Translation/IClassCreator.h"
#include "../../Parsing/Translation/ClassTranslator.h"
#include "World/Objects/Object.h"
#include "World/Objects/ObjectStorage.h"
#include "World/Scene/Scene.h"
#include "World/Hierarchy/HierarchySystem.h"

#include <vector>

namespace Serialization::Parsing::Bindings {
    class ObjectClassCreator final : public IClassCreator {
    private:
        World::Scene::Scene& scene;

        World::Objects::ObjectStorage& Storage() noexcept { return scene.GetObjectStorage(); }
        World::HierarchySystem& Hierarchy() noexcept { return scene.GetHierarchy(); }

    public:
        explicit ObjectClassCreator(World::Scene::Scene& targetScene) noexcept
            : scene(targetScene) {}

        void* Create() override {
            return Storage().CreateObject();
        }

        void Destroy(void* instance) override {
            auto* object = static_cast<World::Objects::Object*>(instance);
            if (!object) return;
            Storage().DeleteObject(object);
        }

        void Attach(void* instance, const std::vector<void*>& parents) override {
            auto* object = static_cast<World::Objects::Object*>(instance);
            if (!object) return;

            for (void* parentRaw : parents) {
                auto* parent = static_cast<World::Objects::Object*>(parentRaw);
                if (!parent) continue;
                Hierarchy().AddCommunication(object, { parent }, true);
            }
        }

        void Detach(void* instance, const std::vector<void*>& parents) override {
            auto* object = static_cast<World::Objects::Object*>(instance);
            if (!object) return;

            for (void* parentRaw : parents) {
                auto* parent = static_cast<World::Objects::Object*>(parentRaw);
                if (!parent) continue;
                Hierarchy().RemoveCommunication(object, parent, true);
            }
        }
    };

    inline void RegisterObjectBindings(ClassTranslator& ct, World::Scene::Scene& scene) {
        ct.RegisterCustom<World::Objects::Object>(
            std::make_unique<ObjectClassCreator>(scene)
        );
    }
}