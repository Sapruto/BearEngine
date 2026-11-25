#include "World/Scene/Scene.h"

#include "World/Models/SceneModel.h"

#include <algorithm>
#include <utility>

using namespace World::Scene;

void Scene::AwakeScene() {
    for (auto& entry : modelStorage.GetModels()) {
        if (entry.ptr) entry.ptr->OnAwakeScene();
    }
}

void Scene::StartScene() {
    for (auto& entry : modelStorage.GetModels()) {
        if (entry.ptr) entry.ptr->OnStartScene();
    }
}

void Scene::UpdateScene() {
    for (auto& entry : modelStorage.GetModels()) {
        if (entry.ptr) entry.ptr->OnUpdateScene();
    }
}

void Scene::DestroyScene() {
    for (auto& entry : modelStorage.GetModels()) {
        if (entry.ptr) entry.ptr->OnDestroyScene();
    }
}