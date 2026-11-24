#pragma once

#include "../Models/ModelStorages.h"

#include "../Behaviours/MonoBehaviour.h"
#include "../Behaviours/SceneBehaviourModel.h"

namespace World::Creation {
    class BehaviourBuilder {
    public:
        inline static void PopulateBehaviour(Models::ObjectModelStorage& objectModelStorage) {
            objectModelStorage.Emplace<Behaviours::ObjectBehaviourModel>();
        }
        
        inline static void PopulateBehaviour(Models::SceneModelStorage& sceneModelStorage) {
            sceneModelStorage.Emplace<Behaviours::SceneBehaviourModel>();
        }
    };
}