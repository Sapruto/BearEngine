#include "Engine/Serialization_V2/Parsing/Serialization/Serializator.h"

#include "Engine/Serialization_V2/Meta/MetaStorage.h"
#include "Engine/Serialization_V2/Archive/Base/IWriteArchive.h"
#include "Engine/Serialization_V2/Parsing/Keys.h"
#include "Domains/Core/DomainRoot.h"
#include "Systems/Core/Application.h"
#include "World/Hierarchy/HierarchySystem.h"
#include "World/Objects/ObjectStorage.h"
#include "World/Scene/Scene.h"
#include "World/Scene/SceneEventBus.h"
#include "World/WorldLoop.h"

using namespace Serialization::Parsing;

Serializator::Serializator()
    : metaStorage(Meta::GetMetaStorage()) {}

void Serializator::SerializeSceneModels(const World::Models::SceneModelStorage& storage, Archive::IWriteArchive& out) {
    storage.ForEach([](auto& item) {
        
    });
}

void Serializator::SerializeObjects(const World::Objects::ObjectStorage& storage, Archive::IWriteArchive& out) {
    
}

void Serializator::SerializeHierarchy(const World::HierarchySystem& hierarchy, Archive::IWriteArchive& out) {

}

void Serializator::SerializeEvents(const World::Scene::SceneEventBus& events, Archive::IWriteArchive& out) {

}

void Serializator::SerializeDomains(const Domains::DomainRoot& domains, Archive::IWriteArchive& out) {

}

void Serializator::SerializeApplication(const Systems::Application& application, Archive::IWriteArchive& out) {

}

void Serializator::SerializeSceneData(const World::Scene::Scene& scene, Archive::IWriteArchive& out) {
    SerializeSceneModels(scene.GetModelStorage(), out);
    SerializeObjects(scene.GetObjectStorage(), out);
    SerializeHierarchy(scene.GetHierarchy(), out);
    SerializeEvents(scene.GetEventBus(), out);
}

void Serializator::SerializeWorldData(const World::WorldLoop& world, Archive::IWriteArchive& out) {
    SerializeApplication(world.GetApplication(), out);
    SerializeDomains(world.GetDomainRoot(), out);
}

void Serializator::SerializeScene(const World::WorldLoop& world, const World::Scene::Scene& scene, Archive::IWriteArchive& out) {
    out.BeginObject(Keys::SCENE);

    SerializeSceneData(scene, out);
    SerializeWorldData(world, out);

    out.EndObject();
}