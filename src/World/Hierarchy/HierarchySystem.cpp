#include "World/Hierarchy/HierarchySystem.h"

#include <algorithm>

using namespace World;
using namespace World::Objects;

HierarchyNode* HierarchySystem::FindNode(Object* obj) {
    auto idIt = objectToId.find(obj);
    if (idIt == objectToId.end()) return nullptr;
    
    auto nodeIt = nodes.find(idIt->second);
    return nodeIt != nodes.end() ? &nodeIt->second : nullptr;
}

std::vector<Object*> HierarchySystem::GetObjectsByIds(std::vector<uint32_t> ids) {
    std::vector<Object*> objects;
    objects.reserve(ids.size());
    for (auto& id : ids) {
        objects.push_back(nodes[id].object);
    }
    return objects;
}


void HierarchySystem::AddObject(Object* newObject) {
    if (FindNode(newObject) || !newObject) return;
    
    uint32_t id = nextId.fetch_add(1);
    HierarchyNode node(newObject);
    nodes.emplace(id, node);
    objectToId[newObject] = id;
}
void HierarchySystem::AddCommunication(Object* object, std::vector<Object*> others, bool isChildren) {
    if (!object) return;
    
    HierarchyNode* node = FindNode(object);
    if (!node) {
        AddObject(object);
        node = FindNode(object); 
        if (!node) return; 
    }
    
    uint32_t objectId = objectToId[object];
    
    for (Object* other : others) {
        if (!other || other == object) continue;
        
        HierarchyNode* otherNode = FindNode(other);
        if (!otherNode) {
            AddObject(other);
            otherNode = FindNode(other);
            if (!otherNode) continue;
        }
        
        uint32_t otherId = objectToId[other];
        
        if (isChildren) {
            AddUniqueId(node->childrenIds, otherId);    
            AddUniqueId(otherNode->parentsIds, objectId); 
        } 
        else {
            AddUniqueId(node->parentsIds, otherId);     
            AddUniqueId(otherNode->childrenIds, objectId);
        }
    }
}

void HierarchySystem::RemoveCommunication(Object* object, Object* other, bool isChildren) {
    HierarchyNode* node = FindNode(object);
    HierarchyNode* otherNode = FindNode(other);
    if (!node || !otherNode) return;
    
    uint32_t objectId = objectToId[object];
    uint32_t otherId = objectToId[other];
    
    if (isChildren) {
        auto& children = node->childrenIds;
        children.erase(std::remove(children.begin(), children.end(), otherId), children.end());
        
        auto& parents = otherNode->parentsIds;
        parents.erase(std::remove(parents.begin(), parents.end(), objectId), parents.end());
    }
    else {
        auto& parents = node->parentsIds;
        parents.erase(std::remove(parents.begin(), parents.end(), otherId), parents.end());
        
        auto& children = otherNode->childrenIds;
        children.erase(std::remove(children.begin(), children.end(), objectId), children.end());
    }
}

void HierarchySystem::AddUniqueId(std::vector<uint32_t>& vec, uint32_t id) {
    if (std::find(vec.begin(), vec.end(), id) == vec.end()) {
        vec.push_back(id);
    }
}

void HierarchySystem::AddUniqueObject(std::vector<Object*>& vec, Object* obj) {
    if (std::find(vec.begin(), vec.end(), obj) == vec.end()) {
        vec.push_back(obj);
    }
}

void HierarchySystem::RemoveObjectRecursive(Object* gameObjectToDelete, DeleteStrategy strategy) {
    HierarchyNode* node = FindNode(gameObjectToDelete);
    if (!node) return;
    
    uint32_t deletedId = objectToId[gameObjectToDelete];
    
    if (strategy == DeleteStrategy::CASCADE) {
        for (uint32_t childId : node->childrenIds) {
            auto childIt = nodes.find(childId);
            if (childIt != nodes.end()) {
                RemoveObjectRecursive(childIt->second.object, strategy);
            }
        }
    } 
    else if (strategy == DeleteStrategy::REATTACH_TO_PARENT) {
        for (uint32_t parentId : node->parentsIds) {
            auto parentIt = nodes.find(parentId);
            if (parentIt != nodes.end()) {
                parentIt->second.childrenIds.insert(parentIt->second.childrenIds.end(),
                                                    node->childrenIds.begin(),
                                                    node->childrenIds.end());
            }
        }
        
        for (uint32_t childId : node->childrenIds) {
            auto childIt = nodes.find(childId);
            if (childIt != nodes.end()) {
                childIt->second.parentsIds.insert(childIt->second.parentsIds.end(),
                                                  node->parentsIds.begin(),
                                                  node->parentsIds.end());
                auto& parents = childIt->second.parentsIds;
                parents.erase(std::remove(parents.begin(), parents.end(), deletedId), 
                              parents.end());
            }
        }
    }
    
    for (uint32_t parentId : node->parentsIds) {
        auto parentIt = nodes.find(parentId);
        if (parentIt != nodes.end()) {
            auto& children = parentIt->second.childrenIds;
            children.erase(std::remove(children.begin(), children.end(), deletedId), 
                           children.end());
        }
    }
    
    nodes.erase(deletedId);
    objectToId.erase(gameObjectToDelete);
}

void HierarchySystem::RemoveObject(Object* gameObjectToDelete, DeleteStrategy strategy) {
    HierarchyNode* node = FindNode(gameObjectToDelete);
    if (!node) return;
    
    uint32_t deletedId = objectToId[gameObjectToDelete];
    
    if (strategy == DeleteStrategy::CASCADE) {
        for (uint32_t childId : node->childrenIds) {
            auto childIt = nodes.find(childId);
            if (childIt != nodes.end()) {
                RemoveObjectRecursive(childIt->second.object, strategy);
            }
        }
    } 
    else if (strategy == DeleteStrategy::REATTACH_TO_PARENT) {
        for (uint32_t parentId : node->parentsIds) {
            auto parentIt = nodes.find(parentId);
            if (parentIt != nodes.end()) {
                parentIt->second.childrenIds.insert(parentIt->second.childrenIds.end(),
                                                    node->childrenIds.begin(),
                                                    node->childrenIds.end());
            }
        }
        
        for (uint32_t childId : node->childrenIds) {
            auto childIt = nodes.find(childId);
            if (childIt != nodes.end()) {
                childIt->second.parentsIds.insert(childIt->second.parentsIds.end(),
                                                    node->parentsIds.begin(),
                                                    node->parentsIds.end());
                auto& parents = childIt->second.parentsIds;
                parents.erase(std::remove(parents.begin(), parents.end(), deletedId), 
                                parents.end());
            }
        }
    }
    
    for (uint32_t parentId : node->parentsIds) {
        auto parentIt = nodes.find(parentId);
        if (parentIt != nodes.end()) {
            auto& children = parentIt->second.childrenIds;
            children.erase(std::remove(children.begin(), children.end(), deletedId), 
                            children.end());
        }
    }
    
    nodes.erase(deletedId);
    objectToId.erase(gameObjectToDelete);
}

Object* HierarchySystem::GetParent(Object* gameObject, unsigned int index) {
    HierarchyNode* node = FindNode(gameObject);
    if (!node) {
        AddObject(gameObject); 
        return nullptr;
    }

    if (node->parentsIds.empty()) return nullptr;
    if (index < node->parentsIds.size()) {
        return nodes[node->parentsIds[index]].object;
    }
    return nullptr;
}
std::vector<Object*> HierarchySystem::GetParents(Object* gameObject) {
    HierarchyNode* node = FindNode(gameObject);
    if (!node) {
        AddObject(gameObject); 
        return {};
    }

    return GetObjectsByIds(node->parentsIds);
}

Object* HierarchySystem::GetChild(Object* gameObject, unsigned int index) {
    HierarchyNode* node = FindNode(gameObject);
    if (!node) {
        AddObject(gameObject); 
        return nullptr;
    }

    if (node->childrenIds.empty()) return nullptr;
    if (index < node->childrenIds.size()) {
        return nodes[node->childrenIds[index]].object;
    }
    return nullptr;
}
std::vector<Object*> HierarchySystem::GetChilds(Object* gameObject) {
    HierarchyNode* node = FindNode(gameObject);
    if (!node) {
        AddObject(gameObject); 
        return {};
    }

    return GetObjectsByIds(node->childrenIds);
}

std::unordered_map<int, std::vector<Object*>> HierarchySystem::GetParentTree(Object* gameObject, unsigned int layers) {
    HierarchyNode* node = FindNode(gameObject);
    if (!node) {
        AddObject(gameObject); 
        return std::unordered_map<int, std::vector<Object*>>();
    }

    std::unordered_map<int, std::vector<Object*>> tree;

    std::vector<Object*> oldestParents = GetParents(gameObject);
    tree.emplace(0, oldestParents);

    for (unsigned int layer = 0; layer < layers; layer++) {
        oldestParents = tree[layer];

        std::vector<Object*> newLayerObject;
        for (auto* oldestParent : oldestParents) {
            std::vector<Object*> currentParents = GetParents(oldestParent);
            newLayerObject.insert(newLayerObject.end(), 
                    std::make_move_iterator(currentParents.begin()),
                    std::make_move_iterator(currentParents.end()));

            currentParents.clear();
        }
        tree.emplace(layer + 1, newLayerObject);
        newLayerObject.clear();
    }
    return tree;
}
std::unordered_map<int, std::vector<Object*>> HierarchySystem::GetChildrenTree(Object* gameObject, unsigned int layers) {
    HierarchyNode* node = FindNode(gameObject);
    if (!node) {
        AddObject(gameObject); 
        return std::unordered_map<int, std::vector<Object*>>();
    }

    std::unordered_map<int, std::vector<Object*>> tree;

    std::vector<Object*> yengestChilds = GetChilds(gameObject);
    tree.emplace(0, yengestChilds);

    for (unsigned int layer = 0; layer < layers; layer++) {
        yengestChilds = tree[layer];

        std::vector<Object*> newLayerObject;
        for (auto* yangChild : yengestChilds) {
            std::vector<Object*> currentChilds = GetChilds(yangChild);
            newLayerObject.insert(newLayerObject.end(), 
                    std::make_move_iterator(currentChilds.begin()),
                    std::make_move_iterator(currentChilds.end()));

            currentChilds.clear();
        }
        tree.emplace(layer + 1, newLayerObject);
        newLayerObject.clear();
    }
    return tree;
}

std::unordered_map<int, std::vector<Object*>> HierarchySystem::GetTreeAroundObject(Object* gameObject, unsigned int up, unsigned int down) {
    HierarchyNode* node = FindNode(gameObject);
    if (!node) {
        AddObject(gameObject);
        return std::unordered_map<int, std::vector<Object*>>();
    }

    std::unordered_map<int, std::vector<Object*>> tree;

    tree.emplace(0, std::vector<Object*>{ gameObject });

    std::vector<Object*> currentLayer = { gameObject };
    for (int layer = 1; layer <= static_cast<int>(up); ++layer) {
        std::vector<Object*> nextLayer;
        for (auto* obj : currentLayer) {
            std::vector<Object*> parents = GetParents(obj);
            for (auto* parent : parents) {
                AddUniqueObject(nextLayer, parent);
            }
        }
        if (nextLayer.empty()) break;
        tree.emplace(layer, nextLayer);
        currentLayer = nextLayer;
    }

    currentLayer = { gameObject };
    for (int layer = 1; layer <= static_cast<int>(down); ++layer) {
        std::vector<Object*> nextLayer;
        for (auto* obj : currentLayer) {
            std::vector<Object*> children = GetChilds(obj);
            for (auto* child : children) {
                AddUniqueObject(nextLayer, child);
            }
        }
        if (nextLayer.empty()) break;
        tree.emplace(-layer, nextLayer);
        currentLayer = nextLayer;
    }

    return tree;
}

std::unordered_map<int, std::vector<Object*>> HierarchySystem::GetAllTree() {
    std::unordered_map<int, std::vector<Object*>> tree;

    std::vector<Object*> roots;
    for (auto& [id, node] : nodes) {
        if (node.parentsIds.empty()) {
            roots.push_back(node.object);
        }
    }

    std::vector<Object*> currentLayer = roots;
    int layer = 0;
    while (!currentLayer.empty()) {
        tree.emplace(layer, currentLayer);

        std::vector<Object*> nextLayer;
        for (auto* obj : currentLayer) {
            std::vector<Object*> children = GetChilds(obj);
            for (auto* child : children) {
                AddUniqueObject(nextLayer, child);
            }
        }
        currentLayer = nextLayer;
        ++layer;
    }

    return tree;
}