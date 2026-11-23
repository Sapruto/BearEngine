#pragma once

#include <atomic>
#include <vector>
#include <unordered_map>
#include <cstdint>

#include "World/Objects/Object.h"

struct HierarchyNode {
    Object* object;
    std::vector<uint32_t> parentsIds;
    std::vector<uint32_t> childrenIds;

    HierarchyNode() = default;
    HierarchyNode(Object* object) : object(object) {}
};

enum class DeleteStrategy {
    CASCADE,   
    REATTACH_TO_PARENT 
};

class HierarchySystem {
    std::unordered_map<uint32_t, HierarchyNode> nodes;
    std::unordered_map<Object*, uint32_t> objectToId; 

    std::atomic<uint32_t> nextId = 1;

    void AddUniqueId(std::vector<uint32_t>& vec, uint32_t id);
    void AddUniqueObject(std::vector<Object*>& vec, Object* obj);

    HierarchyNode* FindNode(Object* obj);
    std::vector<Object*> GetObjectsByIds(std::vector<uint32_t> ids);

    void RemoveObjectRecursive(Object* gameObjectToDelete, DeleteStrategy strategy);

public:
    HierarchySystem() = default;
    ~HierarchySystem() = default;

    void AddObject(Object* newObject);

    void AddCommunication(Object* object, std::vector<Object*> others, bool isChildren);
    void RemoveCommunication(Object* object, Object* other, bool isChildren);

    void RemoveObject(Object* gameObjectToDelete, DeleteStrategy strategy);

    Object* GetParent(Object* gameObject, unsigned int index = 0);
    std::vector<Object*> GetParents(Object* gameObject);

    Object* GetChild(Object* gameObject, unsigned int index = 0);
    std::vector<Object*> GetChilds(Object* gameObject);

    std::unordered_map<int, std::vector<Object*>> GetParentTree(Object* gameObject, unsigned int layers);
    std::unordered_map<int, std::vector<Object*>> GetChildrenTree(Object* gameObject, unsigned int layers);
    std::unordered_map<int, std::vector<Object*>> GetTreeAroundObject(Object* gameObject, unsigned int up, unsigned int down);
    
    std::unordered_map<int, std::vector<Object*>> GetAllTree();
};