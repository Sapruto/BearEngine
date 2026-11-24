#pragma once

#include "../Models/ModelStorages.h"

#include "../Data/DataContainer.h"
#include "../Data/DataProvider.h"

namespace World::Creation {
    class DataBuilder {
    public:
        inline static void PopulateDataContainer(Models::ObjectModelStorage& objectModelStorage) {
            objectModelStorage.Emplace<Data::DataContainer>();
        }

        inline static void PopulateDataProvider(Models::SceneModelStorage& sceneModelStorage) {
            sceneModelStorage.Emplace<Data::DataProvider>();
        }
    };
}