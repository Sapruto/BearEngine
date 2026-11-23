#include "World/Objects/Object.h"

#include "World/Components/Component.h"
#include "World/Scene/Scene.h"

#include <vector>
#include <algorithm>
#include <typeindex>

Object::Object(const std::string& name, Scene* scene) 
: name(name), scene(scene) {}

Object::~Object(){
    if (!destroyed) {
        Destroy();
    }  
}

void Object::Initialize() {
    if (initialized) return;

    for(auto& comp : components) {
        if (comp) {
            comp->Initialize();
            comp->SetObject(this);
        }
    }
    initialized = true;
}
void Object::Initialize(Scene* scene) {
    if (initialized) return;

    SetScene(scene);
    for(auto& comp : components) {
        if (comp) {
            comp->Initialize();
            comp->SetObject(this);
        }
    }
    initialized = true;
}

void Object::RemoveComponent(Component* component) {
    if (!component || destroyed || components.empty()) return;
    
    auto it = componentIndexMap.find(component);
    if (it == componentIndexMap.end()) return;
    
    size_t index = it->second;
    size_t lastIndex = components.size() - 1;
    
    component->Destroy();
    component->ClearObject();
    
    componentIndexMap.erase(it);
    
    auto typeIt = componentsByType.find(typeid(*component));
    if (typeIt != componentsByType.end()) {
        typeIt->second.erase(index);
        if (typeIt->second.empty()) {
            componentsByType.erase(typeIt);
        }
    }
    
    if (index != lastIndex) {
        std::swap(components[index], components.back());
        Component* movedComponent = components[index].get();
        componentIndexMap[movedComponent] = index;
        
        std::type_index movedType = typeid(*movedComponent);
        auto& set = componentsByType[movedType];
        set.erase(lastIndex);
        set.insert(index);
    }
    
    components.pop_back();
}

void Object::Awake() {
    if (awaked) return;

    for (auto& comp : components) {
        if (comp) {
            comp->Awake();
        }
    }
    awaked = true;
}

void Object::Start() {
    if (started) return;

    for (auto& comp : components) {
        if (comp) {
            comp->Start();
        }
    }
    started = true;
}

void Object::Update() {
    for (auto& comp : components) {
        if (comp) {
            comp->Update();
        }
    }
}

void Object::Destroy() {
    if (destroyed) return;
    
    for (auto& comp : components) {
        if (comp) {
            comp->Destroy();
            comp->ClearObject();
        }
    }
    
    destroyed = true;
    components.clear();
}


std::vector<Component*> Object::GetComponents() {
    std::vector<Component*> result;
    result.reserve(components.size());
    
    for (const auto& comp : components) {
        result.push_back(comp.get());
    }
    
    return result;
}