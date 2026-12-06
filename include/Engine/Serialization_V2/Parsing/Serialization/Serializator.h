#pragma once

#include "World/Models/ModelStorages.h"

namespace Serialization {
    namespace Meta {
        class MetaStorage;
    }

    namespace Archive {
        class IWriteArchive;
    }
}

namespace Domains {
    class DomainRoot;
}

namespace Systems {
    class Application;
}

namespace World {
    class WorldLoop;
    class HierarchySystem;

    namespace Objects {
        class ObjectStorage;
    }

    namespace Scene {
        class Scene;
        class SceneEventBus;
    }
}

namespace Serialization::Parsing {
    class Serializator {
    private:
        Meta::MetaStorage& metaStorage;

        void SerializeSceneModels(const World::Models::SceneModelStorage& storage, Archive::IWriteArchive& out);
        void SerializeObjects(const World::Objects::ObjectStorage& storage, Archive::IWriteArchive& out);
        void SerializeHierarchy(const World::HierarchySystem& hierarchy, Archive::IWriteArchive& out);
        void SerializeEvents(const World::Scene::SceneEventBus& events, Archive::IWriteArchive& out);
        void SerializeDomains(const Domains::DomainRoot& domains, Archive::IWriteArchive& out);
        void SerializeApplication(const Systems::Application& application, Archive::IWriteArchive& out);

        void SerializeSceneData(const World::Scene::Scene& scene, Archive::IWriteArchive& out);
        void SerializeWorldData(const World::WorldLoop& world, Archive::IWriteArchive& out);

    public:
        Serializator();
        ~Serializator() = default;

        void SerializeScene(const World::WorldLoop& world, const World::Scene::Scene& scene, Archive::IWriteArchive& out);
    };
}