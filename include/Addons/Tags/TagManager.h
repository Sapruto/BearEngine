#pragma once

#include "Aspects/Tags/TagLibrary.h"
#include "World/Objects/Object.h"
#include <vector>
#include <unordered_map>

class TagManager {
private:
    static TagManager* instance;

    std::unordered_map<TagLibrary, std::vector<Object*>, TagLibrary::Hash> taggedObjects;

    TagManager() = default;
    ~TagManager() = default;
    
public:
    static TagManager& GetInstance();

    void RegisterObject(Object* obj, const TagLibrary& tag, bool unreggisstred);
    
    void UnregisterObject(Object* obj);
    
    void ChangeTag(Object* obj, const TagLibrary& newTag);
    
    std::vector<Object*> FindObjectsWithTag(const TagLibrary& tag);
    
    std::vector<TagLibrary> GetAllTags() const;
    
    void Clear();

    static void DestroyInstance();
};