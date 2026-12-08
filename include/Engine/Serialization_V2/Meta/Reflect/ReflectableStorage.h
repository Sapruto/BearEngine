#pragma once

#include "../Classes/IClass.h"

#include <unordered_map>
#include <vector>
#include <algorithm>
#include <cassert>

namespace Serialization::Meta {
    class ReflectableStorage {
    private:
        std::unordered_map<const IMetaClass*, std::vector<void*>> metaToInstances;

    public:
        void Add(const IMetaClass* meta, void* instance) {
            if (meta && instance) {
                metaToInstances[meta].push_back(instance);
            }
        }

        void Remove(const IMetaClass* meta, void* instance) noexcept {
            if (!meta || !instance) return;
            if (auto it = metaToInstances.find(meta); it != metaToInstances.end()) {
                auto& vec = it->second;
                if (auto elemIt = std::ranges::find(vec, instance); elemIt != vec.end()) {
                    *elemIt = vec.back();
                    vec.pop_back();
                }
            }
        }

        const auto& GetAll() const noexcept {
            return metaToInstances;
        }

        const std::vector<void*>* GetInstances(const IMetaClass* meta) const noexcept {
            auto it = metaToInstances.find(meta);
            return (it != metaToInstances.end()) ? &it->second : nullptr;
        }
    };
}