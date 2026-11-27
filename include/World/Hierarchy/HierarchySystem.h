#pragma once

#include <atomic>
#include <vector>
#include <unordered_map>
#include <cstdint>

#include "World/Objects/Object.h"

namespace World {
    struct HierarchyNode {
        Objects::Object* object;
        std::vector<uint32_t> parentsIds;
        std::vector<uint32_t> childrenIds;

        HierarchyNode() = default;
        HierarchyNode(Objects::Object* object) : object(object) {}
    };

    enum class DeleteStrategy {
        CASCADE,   
        REATTACH_TO_PARENT 
    };

    class HierarchySystem {
        std::unordered_map<uint32_t, HierarchyNode> nodes;
        std::unordered_map<Objects::Object*, uint32_t> objectToId; 

        std::atomic<uint32_t> nextId = 1;

        void AddUniqueId(std::vector<uint32_t>& vec, uint32_t id);
        void AddUniqueObject(std::vector<Objects::Object*>& vec, Objects::Object* obj);

        HierarchyNode* FindNode(Objects::Object* obj);
        std::vector<Objects::Object*> GetObjectsByIds(std::vector<uint32_t> ids);

        void RemoveObjectRecursive(Objects::Object* gameObjectToDelete, DeleteStrategy strategy);

    public:
        HierarchySystem() = default;
        ~HierarchySystem() = default;

        void AddObject(Objects::Object* newObject);

        void AddCommunication(Objects::Object* object, std::vector<Objects::Object*> others, bool isChildren);
        void RemoveCommunication(Objects::Object* object, Objects::Object* other, bool isChildren);

        void RemoveObject(Objects::Object* gameObjectToDelete, DeleteStrategy strategy);

        Objects::Object* GetParent(Objects::Object* gameObject, unsigned int index = 0);
        std::vector<Objects::Object*> GetParents(Objects::Object* gameObject);

        Objects::Object* GetChild(Objects::Object* gameObject, unsigned int index = 0);
        std::vector<Objects::Object*> GetChilds(Objects::Object* gameObject);

        std::unordered_map<int, std::vector<Objects::Object*>> GetParentTree(Objects::Object* gameObject, unsigned int layers);
        std::unordered_map<int, std::vector<Objects::Object*>> GetChildrenTree(Objects::Object* gameObject, unsigned int layers);
        std::unordered_map<int, std::vector<Objects::Object*>> GetTreeAroundObject(Objects::Object* gameObject, unsigned int up, unsigned int down);
        
        std::unordered_map<int, std::vector<Objects::Object*>> GetAllTree();

        void AddFromTree(const std::vector<std::pair<Objects::Object*, Objects::Object*>>& edges) {
            for (auto& edge : edges) {
                AddCommunication(edge.second, {edge.first}, true);
            }
        }
    };
}