#pragma once

#include "SceneEventBus.h"
#include "../Objects/Object.h"
#include "../Objects/ObjectStorage.h"
#include "../Hierarchy/HierarchySystem.h"
#include "../Models/ModelStorages.h"

namespace World::Scene {
    class Scene {
    private:
        Models::SceneModelStorage sceneModelStorage;
        HierarchySystem hierarchySystem;
        SceneEventBus eventBus;

        Objects::ObjectStorage objects;

        void OnObjectModelEvent(Objects::Object* object, Models::IObjectModel* model, Objects::ModelEvent event);
        void OnObjectEvent(Objects::Object* object, Objects::ObjectEvent event);

    public:
        Scene();

        void AwakeScene();
        void StartScene();
        void UpdateScene();
        void DestroyScene();

        Models::SceneModelStorage& GetModelStorage() { return sceneModelStorage; }
        HierarchySystem& GetHierarchy() { return hierarchySystem; }
        SceneEventBus& GetEventBus() { return eventBus; }
        Objects::ObjectStorage& GetObjectStorage() { return objects; }

        const Models::SceneModelStorage& GetModelStorage() const { return sceneModelStorage; }
        const HierarchySystem& GetHierarchy() const { return hierarchySystem; }
        const SceneEventBus& GetEventBus() const { return eventBus; }
        const Objects::ObjectStorage& GetObjectStorage() const { return objects; }
    };
}