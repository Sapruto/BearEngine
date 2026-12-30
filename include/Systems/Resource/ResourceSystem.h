#pragma once

#include "../Core/ISystem.h"
#include "ResourceFactory.h"
#include "ResourceRef.h"
#include "Resource.h"

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Resources {
    class ResourceSystem : public Systems::BaseSystem<ResourceSystem> {
    private:
        std::shared_ptr<ResourceContext> context;
        ResourceFactory factory;

    public:
        ResourceSystem() : context(std::make_shared<ResourceContext>()) {}

        ResourceSystem(const ResourceSystem&) = delete;
        ResourceSystem& operator=(const ResourceSystem&) = delete;

        ~ResourceSystem() {
            ClearAll();
        }

        template<typename ResourceT>
            requires (std::is_base_of_v<Resource, ResourceT>)
        void RegisterResource() {
            factory.RegisterResource<ResourceT>();
        }

        template<typename ResourceT>
            requires (std::is_base_of_v<Resource, ResourceT>)
        void RegisterResource(ResourceFactory::CreatorFunc func) {
            factory.RegisterResource<ResourceT>(std::move(func));
        }

        template<typename ResourceT>
            requires (std::is_base_of_v<Resource, ResourceT>)
        ResourceRef<ResourceT> Load(const std::string& pathName) {
            ResourceId existingId = context->FindByPath(pathName);
            if (existingId != InvalidResourceId) {
                if (context->Get<ResourceT>(existingId) != nullptr) {
                    return ResourceRef<ResourceT>(context, existingId);
                }
                return {};
            }

            std::unique_ptr<ResourceT> res = factory.CreateResource<ResourceT>(pathName);
            if (!res) {
                return {};
            }

            if (!res->Load()) {
                return {};
            }

            ResourceId newId = context->Emplace(pathName, std::move(res));
            return ResourceRef<ResourceT>(context, newId);
        }

        void ClearAll() {
            if (context) {
                context->ClearAll();
            }
        }

        size_t GetResourceCount() const {
            return context ? context->GetCount() : 0;
        }

        std::vector<std::string> GetLoadedResources() const {
            return context ? context->GetLoadedPaths() : std::vector<std::string>{};
        }

        static std::string_view GetSystemNameStatic() {
            return std::string_view("resource_system");
        }
    };
}