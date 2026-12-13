#pragma once

#include "General/TypeGeneration/TypeId.h"
#include "IClassCreator.h"

#include <memory>
#include <unordered_map>
#include <type_traits>
#include <vector>
#include <utility>

namespace Serialization::Parsing {
    template<typename T>
    class DefaultClassCreator final : public IClassCreator {
    public:
        void* Create() override { return new T(); }
        void Destroy(void* instance) override { delete static_cast<T*>(instance); }
        void Attach(void*, const std::vector<void*>&) override {}
        void Detach(void*, const std::vector<void*>&) override {}
    };

    class ClassTranslator {
    private:
        std::unordered_map<General::Typing::TypeId, std::unique_ptr<IClassCreator>> registry;

    public:
        template<typename T>
            requires (std::is_default_constructible_v<T>)
        void Register() {
            constexpr General::Typing::TypeId id = General::Typing::GetTypeId<T>();
            registry[id] = std::make_unique<DefaultClassCreator<T>>();
        }

        template<typename T>
        void RegisterCustom(std::unique_ptr<IClassCreator> creator) {
            constexpr General::Typing::TypeId id = General::Typing::GetTypeId<T>();
            registry[id] = std::move(creator);
        }

        void RegisterCustom(General::Typing::TypeId typeId, std::unique_ptr<IClassCreator> creator) {
            registry[typeId] = std::move(creator);
        }

        [[nodiscard]] bool Contains(General::Typing::TypeId typeId) const noexcept {
            return registry.contains(typeId);
        }

        [[nodiscard]] void* Create(General::Typing::TypeId typeId) const {
            if (auto it = registry.find(typeId); it != registry.end() && it->second) {
                return it->second->Create();
            }
            return nullptr;
        }

        void Destroy(General::Typing::TypeId typeId, void* instance) const {
            if (!instance) return;
            if (auto it = registry.find(typeId); it != registry.end() && it->second) {
                it->second->Destroy(instance);
            }
        }

        void Attach(General::Typing::TypeId typeId, void* instance, const std::vector<void*>& parents) const {
            if (!instance) return;
            if (auto it = registry.find(typeId); it != registry.end() && it->second) {
                it->second->Attach(instance, parents);
            }
        }

        void Detach(General::Typing::TypeId typeId, void* instance, const std::vector<void*>& parents) const {
            if (!instance) return;
            if (auto it = registry.find(typeId); it != registry.end() && it->second) {
                it->second->Detach(instance, parents);
            }
        }
    };
}