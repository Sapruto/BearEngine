#pragma once

#include "General/TypeGeneration/TypeId.h"
#include "Resource.h"

#include <string>
#include <memory>
#include <functional>
#include <unordered_map>
#include <type_traits>

namespace Resources {
    class ResourceFactory {
    public:
        using CreatorFunc = std::function<std::unique_ptr<Resource>(const std::string&)>;

    private:
        std::unordered_map<General::Typing::TypeId, CreatorFunc> typeToCreator;

    public:
        template<typename ResourceT>
        void RegisterResource(CreatorFunc func) {
            static_assert(std::is_base_of_v<Resource, ResourceT>, "ResourceT must derive from Resource");
            typeToCreator[General::Typing::GetTypeId<ResourceT>()] = std::move(func);
        }

        template<typename ResourceT>
        void RegisterResource() {
            RegisterResource<ResourceT>([](const std::string& path) {
                return std::make_unique<ResourceT>(path);
            });
        }

        template<typename ResourceT>
        std::unique_ptr<ResourceT> CreateResource(const std::string& path) const {
            static_assert(std::is_base_of_v<Resource, ResourceT>, "ResourceT must derive from Resource");
            
            auto it = typeToCreator.find(General::Typing::GetTypeId<ResourceT>());
            if (it == typeToCreator.end() || !it->second) {
                return nullptr;
            }

            std::unique_ptr<Resource> baseRes = it->second(path);
            return std::unique_ptr<ResourceT>(static_cast<ResourceT*>(baseRes.release()));
        }

        template<typename ResourceT>
        bool IsRegistered() const {
            return typeToCreator.find(General::Typing::GetTypeId<ResourceT>()) != typeToCreator.end();
        }
    };
}