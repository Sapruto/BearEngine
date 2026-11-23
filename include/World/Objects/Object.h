#pragma once

#include <vector>
#include <algorithm>
#include <memory>
#include <typeindex>
#include <unordered_set>
#include <unordered_map>

class Component;
class HierarchySystem;
class Scene;

class Object {
private:
    std::vector<std::unique_ptr<Component>> components;
    std::unordered_map<Component*, size_t> componentIndexMap;
    std::unordered_map<std::type_index, std::unordered_set<size_t>> componentsByType;

    HierarchySystem* hierarchySystem{nullptr};

    bool initialized{false};
    bool awaked{false};
    bool started{false};
    bool destroyed{false}; 

    std::string name;

    Scene* scene{nullptr};

    template<typename T>
    T* AddComponentInternal(std::unique_ptr<T>&& component) {
        component->SetObject(this);
        T* ptr = component.get();
        
        size_t index = components.size();
        componentIndexMap[ptr] = index;
        components.push_back(std::move(component));
        componentsByType[typeid(T)].insert(index);
        
        if (initialized) ptr->Initialize();
        if (awaked) ptr->Awake();
        if (started) ptr->Start();
        
        return ptr;
    }
    
public:
    Object(const std::string& name = "Object", Scene* scene = nullptr);
    virtual ~Object();

    void Initialize();
    void Initialize(Scene* scene);
    
    template<typename T, typename... Args>
    T* AddComponent(Args&&... args) {
        static_assert(std::is_base_of<Component, T>::value, "T must be derived from Component");
        
        auto component = std::make_unique<T>(std::forward<Args>(args)...);
        return AddComponentInternal(std::move(component));
    }
    template<typename T>
    T* TakeComponentByPtr(T* component) {
        static_assert(std::is_base_of_v<Component, T>, "T must be derived from Component");

        if (!component) return nullptr;

        std::unique_ptr<T> ptr(component);
        return AddComponentInternal(std::move(ptr));
    }
    template<typename T>
    T* TakeComponent(std::unique_ptr<T> component) {
        static_assert(std::is_base_of_v<Component, T>, "T must be derived from Component");

        if (!component) return nullptr;

        return AddComponentInternal(std::move(component));
    }
    
    void RemoveComponent(Component* component);

    template<typename T>
    T* GetComponentOfType() {
        if (destroyed) return nullptr;
        
        auto it = componentsByType.find(typeid(T));
        if (it != componentsByType.end() && !it->second.empty()) {
            size_t index = *it->second.begin();
            if (index < components.size()) {
                return static_cast<T*>(components[index].get());
            }
        }
        return nullptr;
    }

    template<typename T>
    T* GetComponentDerivedByType() {
        if (destroyed) return nullptr;
        for (auto& c : components)
            if (auto* p = dynamic_cast<T*>(c.get())) return p;
        return nullptr;
    }
    
    template<typename T>
    std::vector<T*> GetComponentsOfType() {
        std::vector<T*> result;
        if (destroyed) return result;
        
        auto it = componentsByType.find(typeid(T));
        if (it != componentsByType.end()) {
            result.reserve(it->second.size());
            for (size_t index : it->second) {
                if (index < components.size()) {
                    result.push_back(static_cast<T*>(components[index].get()));
                }
            }
        }
        return result;
    }
    
    template<typename T>
    bool HasComponent() const {
        if (destroyed) return false;
        
        auto it = componentsByType.find(typeid(T));
        return it != componentsByType.end() && !it->second.empty();
    }
    
    template<typename T>
    size_t GetComponentCount() const {
        auto it = componentsByType.find(typeid(T));
        return (it != componentsByType.end()) ? it->second.size() : 0;
    }
    
    void Awake();
    void Start();
    void Update();
    void Destroy();
    
    std::vector<Component*> GetComponents();

    std::string GetName() const { return name; }
    void SetName(const std::string& newName) { name = newName; }

    void SetHierarchySystem(HierarchySystem* system) { hierarchySystem = system; }
    HierarchySystem* GetHierarchySystem() const { 
        return hierarchySystem;
    }

    Scene* GetScene() const { return scene; }
    void SetScene(Scene* scene) { this->scene = scene; }

    bool IsDestroyed() const { return destroyed; }
    bool IsInitialized() const { return initialized; }
    bool IsStarted() const { return started; }
};