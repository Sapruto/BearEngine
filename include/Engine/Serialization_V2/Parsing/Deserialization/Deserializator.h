#pragma once

#include "../../Meta/MetaStorage.h"
#include "../../Archive/Base/IReadArchive.h"
#include "../Keys.h"
#include "World/Scene/Scene.h"

#include <memory>

namespace Serialization::Parsing {
    class Deserializator {
    private:
        Meta::MetaStorage& metaStorage;

    public:
        Deserializator() : metaStorage(Meta::GetMetaStorage()) {}
        ~Deserializator() = default;

        std::unique_ptr<World::Scene::Scene> DeserializeScene(Archive::IReadArchive& archive) {
            archive.BeginObject(Keys::SCENE);

            std::string_view nextKey;
            while (archive.NextKey(nextKey)) {
                
            }

            archive.EndObject();
        }
    };
}