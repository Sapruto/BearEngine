#pragma once

#include "ObjectFinder.h"
#include "ComponentCatalog.h"

#include "../Objects/Object.h"
#include "../Hierarchy/HierarchySystem.h"
#include "World/Models/ModelStorages.h"

#include <memory>
#include <vector>
#include <string>

class Component;

namespace World::Scene {
    class Scene {
    private:
        Models::SceneModelStorage modelStorage;
        HierarchySystem hierarchySystem;

        

    public:
        Scene() = default;

        void AwakeScene();
        void StartScene();
        void UpdateScene();
        void DestroyScene();

        Models::SceneModelStorage& GetModelStoraget() { return modelStorage; }
    };
}