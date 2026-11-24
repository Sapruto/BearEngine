#pragma once

#include "ObjectFinder.h"
#include "SceneEventBus.h"
#include "ComponentCatalog.h"

#include "../Objects/Object.h"
#include "../Hierarchy/HierarchySystem.h"
#include "SceneEvent.h"

#include <memory>
#include <vector>
#include <string>

class Component;

namespace World::Scene {
    class Scene {
    private:
        ObjectFinder finder;
        SceneEventBus eventBus;
        ComponentCatalog componentCatalog;

        std::vector<std::unique_ptr<Object>> gameObjects;
        std::vector<Object*> objectsToRemove;

        std::unique_ptr<HierarchySystem> hierarchySystem;

        bool isUpdating = false;
        bool isDestroyed = false;
        bool isActive = true;
        bool isInitialized = false;

        std::string sceneName;
        bool isDirty = false;

    public:
        Scene();
        explicit Scene(const std::string& name);
        Scene(const Scene&) = delete;
        Scene& operator=(const Scene&) = delete;
        Scene(Scene&&) = default;
        Scene& operator=(Scene&&) = default;
        ~Scene() = default;

        Object* AddObject(std::unique_ptr<Object> gameObject);
        void AddObjects(std::vector<std::unique_ptr<Object>> objects);
        Object* CreateObject();
        void RemoveObject(Object* gameObject);
        void QueueRemoveObject(Object* gameObject);
        void ProcessRemovalQueue();

        template<typename T>
        std::vector<Object*> FindObjectsWithComponent() {
            return finder.Find<T>([this]() {
                std::vector<Object*> result;
                for (const auto& obj : gameObjects) {
                    if (obj && !obj->IsDestroyed() && obj->GetComponentOfType<T>() != nullptr) {
                        result.push_back(obj.get());
                    }
                }
                return result;
            });
        }
        const std::vector<Object*> GetObjects() const;

        void SetActive(bool active);
        void InitializeScene();
        void AwakeScene();
        void StartScene();
        void UpdateScene();
        void DestroyScene();

        void MarkDirty() { isDirty = true; }
        bool IsDirty() const { return isDirty; }
        void ClearDirty() { isDirty = false; }

        void SetName(const std::string& newName) { sceneName = newName; }
        std::string GetName() const { return sceneName; }

        bool IsActive() const { return isActive; }
        bool IsInitialized() const { return isInitialized; }
        bool IsDestroyed() const { return isDestroyed; }

        HierarchySystem* GetHierarchySystem() { return hierarchySystem.get(); }
        const HierarchySystem* GetHierarchySystem() const { return hierarchySystem.get(); }

        ObjectFinder& GetFinder() { return finder; }
        SceneEventBus& GetEventBus() { return eventBus; }
        ComponentCatalog& GetCatalog() { return componentCatalog; }
    };
}