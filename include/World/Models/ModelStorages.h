#pragma once

#include "ModelTraits.h"
#include "ModelsFwd.h"

#include <algorithm>
#include <concepts>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace World::Models {
    template<typename T>
    concept HasStaticTypeId = requires {
        { T::StaticTypeId() } -> std::convertible_to<ModelTypeId>;
    };

    template<typename BaseClass>
    class StorageT {
    public:
        struct Entry {
            ModelTypeId id = 0;
            std::unique_ptr<BaseClass> ptr;
        };

    private:
        std::vector<Entry> items;

        Entry* Find(ModelTypeId id) noexcept {
            auto it = std::lower_bound(items.begin(), items.end(), id,
                [](const Entry& e, ModelTypeId v) { return e.id < v; });
            return (it != items.end() && it->id == id) ? &*it : nullptr;
        }

        const Entry* Find(ModelTypeId id) const noexcept {
            auto it = std::lower_bound(items.begin(), items.end(), id,
                [](const Entry& e, ModelTypeId v) { return e.id < v; });
            return (it != items.end() && it->id == id) ? &*it : nullptr;
        }

    public:
        template<typename Derived, typename... Args>
            requires (std::is_base_of_v<BaseClass, Derived> && HasStaticTypeId<Derived>)
        bool Emplace(Args&&... args) {
            const ModelTypeId id = static_cast<ModelTypeId>(Derived::StaticTypeId());

            auto it = std::lower_bound(items.begin(), items.end(), id,
                [](const Entry& e, ModelTypeId v) { return e.id < v; });

            if (it != items.end() && it->id == id) {
                if (it->ptr) return false;
                it->ptr = std::make_unique<Derived>(std::forward<Args>(args)...);
                return true;
            }

            items.insert(it, Entry{id, std::make_unique<Derived>(std::forward<Args>(args)...)});
            return true;
        }

        template<typename Derived>
            requires (std::is_base_of_v<BaseClass, Derived> && HasStaticTypeId<Derived>)
        Derived* Get() noexcept {
            const ModelTypeId id = static_cast<ModelTypeId>(Derived::StaticTypeId());
            if (Entry* e = Find(id)) return static_cast<Derived*>(e->ptr.get());
            return nullptr;
        }

        template<typename Derived>
            requires (std::is_base_of_v<BaseClass, Derived> && HasStaticTypeId<Derived>)
        const Derived* Get() const noexcept {
            constexpr ModelTypeId id = Derived::StaticTypeId();
            if (const Entry* e = Find(id)) return static_cast<const Derived*>(e->ptr.get());
            return nullptr;
        }

        const std::vector<Entry>& GetModels() {
            return items;
        }

        BaseClass* GetById(ModelTypeId id) noexcept {
            if (Entry* e = Find(id)) return e->ptr.get();
            return nullptr;
        }

        template<typename Derived>
            requires (std::is_base_of_v<BaseClass, Derived> && HasStaticTypeId<Derived>)
        bool Remove() {
            constexpr ModelTypeId id = Derived::StaticTypeId();
            return RemoveById(id);
        }

        bool RemoveById(ModelTypeId id) {
            auto it = std::lower_bound(items.begin(), items.end(), id,
                [](const Entry& e, ModelTypeId v) { return e.id < v; });

            if (it != items.end() && it->id == id) {
                items.erase(it);
                return true;
            }
            return false;
        }

        template<typename Fn>
        void ForEach(Fn&& fn) {
            for (auto& e : items) {
                if (e.ptr) fn(*e.ptr);
            }
        }

        template<typename Fn>
        void ForEach(Fn&& fn) const {
            for (auto& e : items) {
                if (e.ptr) fn(*e.ptr);
            }
        }
    };

    using ObjectModelStorage = StorageT<IObjectModel>;
    using SceneModelStorage = StorageT<ISceneModel>;
}