#pragma once

#include "General/TypeGeneration/TypeId.h"
#include "ObjectModel.h"
#include "SceneModel.h"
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
        { T::StaticTypeId() } -> std::convertible_to<General::Typing::TypeId>;
    };

    template<typename BaseClass>
    class StorageT {
    public:
        struct Entry {
            General::Typing::TypeId id = 0;
            std::unique_ptr<BaseClass> ptr;
        };

    private:
        std::vector<Entry> items;

        Entry* Find(General::Typing::TypeId id) noexcept {
            auto it = std::lower_bound(items.begin(), items.end(), id,
                [](const Entry& e, General::Typing::TypeId v) { return e.id < v; });
            return (it != items.end() && it->id == id) ? &*it : nullptr;
        }

        const Entry* Find(General::Typing::TypeId id) const noexcept {
            auto it = std::lower_bound(items.begin(), items.end(), id,
                [](const Entry& e, General::Typing::TypeId v) { return e.id < v; });
            return (it != items.end() && it->id == id) ? &*it : nullptr;
        }

    public:
        template<typename Derived, typename... Args>
            requires (std::is_base_of_v<BaseClass, Derived> && HasStaticTypeId<Derived>)
        bool Emplace(Args&&... args) {
            const General::Typing::TypeId id = static_cast<General::Typing::TypeId>(Derived::StaticTypeId());

            auto it = std::lower_bound(items.begin(), items.end(), id,
                [](const Entry& e, General::Typing::TypeId v) { return e.id < v; });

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
            const General::Typing::TypeId id = static_cast<General::Typing::TypeId>(Derived::StaticTypeId());
            if (Entry* e = Find(id)) return static_cast<Derived*>(e->ptr.get());
            return nullptr;
        }

        template<typename Derived>
            requires (std::is_base_of_v<BaseClass, Derived> && HasStaticTypeId<Derived>)
        const Derived* Get() const noexcept {
            constexpr General::Typing::TypeId id = Derived::StaticTypeId();
            if (const Entry* e = Find(id)) return static_cast<const Derived*>(e->ptr.get());
            return nullptr;
        }

        const std::vector<Entry>& GetModels() {
            return items;
        }

        BaseClass* GetById(General::Typing::TypeId id) noexcept {
            if (Entry* e = Find(id)) return e->ptr.get();
            return nullptr;
        }

        template<typename Derived>
            requires (std::is_base_of_v<BaseClass, Derived> && HasStaticTypeId<Derived>)
        bool Remove() {
            constexpr General::Typing::TypeId id = Derived::StaticTypeId();
            return RemoveById(id);
        }

        bool RemoveById(General::Typing::TypeId id) {
            auto it = std::lower_bound(items.begin(), items.end(), id,
                [](const Entry& e, General::Typing::TypeId v) { return e.id < v; });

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