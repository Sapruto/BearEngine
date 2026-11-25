#pragma once

#include "Object.h"
#include "World/Models/ModelTraits.h"

#include <algorithm>
#include <memory>
#include <vector>

namespace World::Objects {
    class ObjectStorage {
    private:
        std::vector<std::unique_ptr<Object>> objects;
        std::vector<Object*> pendingDestroy;
        bool isLocked = false;

    public:
        ObjectStorage() = default;
        ~ObjectStorage() = default;

        Object* CreateObject() {
            auto& ptr = objects.emplace_back(std::make_unique<Object>());
            return ptr.get();
        }

        bool DeleteObject(Object* object) {
            if (!object) return false;

            if (isLocked) {
                if (std::ranges::find(pendingDestroy, object) == pendingDestroy.end()) {
                    pendingDestroy.push_back(object);
                }
                return true;
            }

            auto it = std::ranges::find_if(objects,
                [object](const std::unique_ptr<Object>& ptr) { return ptr.get() == object; });

            if (it == objects.end()) return false;

            *it = std::move(objects.back());
            objects.pop_back();
            return true;
        }

        template<Models::IsObjectModel ModelT>
        std::vector<Object*> GetObjectsWithModel() const {
            std::vector<Object*> result;
            for (const auto& obj : objects) {
                if (obj && obj->HasModel<ModelT>()) {
                    result.push_back(obj.get());
                }
            }
            return result;
        }

        template<Models::IsObjectModel ModelT, typename Fn>
        void ForEachWithModel(Fn&& fn) {
            for (auto& obj : objects) {
                if (obj) {
                    if (auto* model = obj->GetModel<ModelT>()) {
                        fn(*obj, *model);
                    }
                }
            }
        }

        void SetLocked(bool locked) noexcept { isLocked = locked; }

        void FlushPendingDestroy() {
            if (pendingDestroy.empty()) return;
            for (Object* obj : pendingDestroy) {
                DeleteObject(obj);
            }
            pendingDestroy.clear();
        }
    };
}