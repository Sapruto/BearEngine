#include "World/Scene/Scene.h"

#include "World/Models/SceneModel.h"

using namespace World::Scene;

Scene::Scene() {
    eventBus.SetOwner(this);
    objects.GetSignal().Connect<&Scene::OnObjectEvent>(this);
    objects.ConnectAllObjects<&Scene::OnObjectModelEvent>(this);
}

void Scene::OnObjectModelEvent([[maybe_unused]] Objects::Object* object, Models::IObjectModel* model, Objects::ModelEvent event) {
    if (!model) return;

    Models::ISceneModel* sceneModel = sceneModelStorage.GetById(model->GetTypeId());
    if (!sceneModel) return;

    switch (event) {
        case Objects::ModelEvent::ADD_MODEL:
            sceneModel->RegisterObject(model);
            break;
        case Objects::ModelEvent::REMOVE_MODEL:
            sceneModel->UnregisterObject(model);
            break;
    }
}

void Scene::OnObjectEvent(Objects::Object* object, Objects::ObjectEvent event) {
    if (object) {
        switch (event) {
            case Objects::ObjectEvent::ADD_OBJECT:
                hierarchySystem.AddObject(object);
                eventBus.OnAddObject(object);
                break;
            case Objects::ObjectEvent::REMOVE_OBJECT:
                hierarchySystem.RemoveObject(object, DeleteStrategy::REATTACH_TO_PARENT);
                eventBus.OnRemoveObject(object);
                break;
        }
    }
}

void Scene::AwakeScene() {
    for (auto& entry : sceneModelStorage.GetModels()) {
        if (entry.ptr) entry.ptr->OnAwakeScene();
    }
    eventBus.OnAwakeScene();
}

void Scene::StartScene() {
    for (auto& entry : sceneModelStorage.GetModels()) {
        if (entry.ptr) entry.ptr->OnStartScene();
    }
    eventBus.OnStartScene();
}

void Scene::UpdateScene() {
    objects.SetLocked(true);

    for (auto& entry : sceneModelStorage.GetModels()) {
        if (entry.ptr) entry.ptr->OnUpdateScene();
    }
    eventBus.OnUpdateScene();

    objects.SetLocked(false);
    objects.FlushPendingDestroy();
}

void Scene::DestroyScene() {
    eventBus.OnDestroyScene();
    for (auto& entry : sceneModelStorage.GetModels()) {
        if (entry.ptr) entry.ptr->OnDestroyScene();
    }
}