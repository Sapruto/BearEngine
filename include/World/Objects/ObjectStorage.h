#pragma once

#include "Object.h"
#include "../Signal.h"
#include "../Models/ModelTraits.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace World::Objects {
    using StorageIndex = std::size_t;

    enum class ObjectEvent {
        ADD_OBJECT,
        REMOVE_OBJECT
    };

    class ObjectStorage {
        using ObjectActionSignal = Signals::SingleSignal<Object*, ObjectEvent>;
        using ObjectModelSlot = Object::ModelActionSignal::Slot;

    private:
        std::vector<std::unique_ptr<Object>> objects;
        std::vector<StorageIndex> freeIndices;
        std::vector<Object*> pendingDestroy;
        bool isLocked = false;

        ObjectActionSignal signal;
        ObjectModelSlot defaultObjectModelSlot;

    public:
        ObjectStorage() = default;
        ~ObjectStorage() = default;

        void SetObjectsModelListener(ObjectModelSlot slot) noexcept {
            defaultObjectModelSlot = slot;
            for (auto& obj : objects) {
                if (obj) {
                    obj->GetSignal().Connect(slot);
                }
            }
        }

        template<auto Method, typename T>
        void ConnectAllObjects(T* instance) noexcept {
            SetObjectsModelListener(ObjectModelSlot::template Bind<Method>(instance));
        }

        Object* CreateObject() {
            auto newObj = std::make_unique<Object>();
            Object* raw = newObj.get();
            StorageIndex index = 0;

            if (!freeIndices.empty()) {
                index = freeIndices.back();
                freeIndices.pop_back();
                objects[index] = std::move(newObj);
            }
            else {
                index = objects.size();
                objects.push_back(std::move(newObj));
            }

            raw->SetStorageIndex(index);

            if (defaultObjectModelSlot) {
                raw->GetSignal().Connect(defaultObjectModelSlot);
            }

            signal.Emit(raw, ObjectEvent::ADD_OBJECT);
            return raw;
        }

        bool DeleteObject(Object* object) {
            if (!object) return false;

            const StorageIndex index = object->GetStorageIndex();
            if (index >= objects.size() || objects[index].get() != object) {
                return false;
            }

            if (isLocked) {
                if (std::ranges::find(pendingDestroy, object) == pendingDestroy.end()) {
                    pendingDestroy.push_back(object);
                }
                return true;
            }

            signal.Emit(object, ObjectEvent::REMOVE_OBJECT);
            object->GetSignal().Clear();

            objects[index].reset();
            freeIndices.push_back(index);

            return true;
        }

        bool DeleteObjectByIndex(StorageIndex index) {
            if (index >= objects.size() || !objects[index]) return false;
            return DeleteObject(objects[index].get());
        }

        Object* GetObjectByIndex(StorageIndex index) noexcept {
            return (index < objects.size()) ? objects[index].get() : nullptr;
        }

        const Object* GetObjectByIndex(StorageIndex index) const noexcept {
            return (index < objects.size()) ? objects[index].get() : nullptr;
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

            std::vector<Object*> toDestroy;
            toDestroy.swap(pendingDestroy);

            for (Object* obj : toDestroy) {
                DeleteObject(obj);
            }
        }

        ObjectActionSignal& GetSignal() { return signal; }

        const std::vector<std::unique_ptr<Object>>& GetObjects() const { return objects; }
    };
}