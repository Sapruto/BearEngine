#pragma once

#include "General/TypeGeneration/TypeId.h"
#include "Resource.h"

#include <cstdint>
#include <memory>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace Resources {
    using ResourceId = uint64_t;
    inline constexpr ResourceId InvalidResourceId = 0;

    class ResourceContext {
    private:
        struct Entry {
            std::unique_ptr<Resource> resource;
            General::Typing::TypeId typeId;
            uint32_t refCount = 0;
        };

        std::unordered_map<ResourceId, Entry> entries;
        std::unordered_map<std::string, ResourceId> pathToId;
        ResourceId nextId = 1;

    public:
        ResourceContext() = default;
        ~ResourceContext() { ClearAll(); }

        ResourceContext(const ResourceContext&) = delete;
        ResourceContext& operator=(const ResourceContext&) = delete;

        ResourceId FindByPath(const std::string& path) const {
            auto it = pathToId.find(path);
            return it != pathToId.end() ? it->second : InvalidResourceId;
        }

        template<typename ResourceT>
            requires (std::is_base_of_v<Resource, ResourceT>)
        ResourceId Emplace(const std::string& path, std::unique_ptr<ResourceT> res) {
            ResourceId id = nextId++;
            pathToId[path] = id;
            entries.emplace(id, Entry{
                std::move(res),
                General::Typing::GetTypeId<ResourceT>(),
                0
            });
            return id;
        }

        void AddRef(ResourceId id) {
            if (auto it = entries.find(id); it != entries.end()) {
                it->second.refCount++;
            }
        }

        void Release(ResourceId id) {
            auto it = entries.find(id);
            if (it == entries.end()) return;

            if (it->second.refCount > 0) {
                it->second.refCount--;
            }

            if (it->second.refCount == 0) {
                pathToId.erase(it->second.resource->GetPath());
                it->second.resource->Unload();
                entries.erase(it);
            }
        }

        template<typename ResourceT>
            requires (std::is_base_of_v<Resource, ResourceT>)
        ResourceT* Get(ResourceId id) const {
            auto it = entries.find(id);
            if (it == entries.end()) return nullptr;

            if (it->second.typeId != General::Typing::GetTypeId<ResourceT>()) {
                return nullptr;
            }
            return static_cast<ResourceT*>(it->second.resource.get());
        }

        void ClearAll() {
            for (auto& [id, entry] : entries) {
                if (entry.resource) {
                    entry.resource->Unload();
                }
            }
            entries.clear();
            pathToId.clear();
        }

        size_t GetCount() const { return entries.size(); }

        std::vector<std::string> GetLoadedPaths() const {
            std::vector<std::string> result;
            result.reserve(pathToId.size());
            for (const auto& [path, id] : pathToId) {
                result.push_back(path);
            }
            return result;
        }
    };

    template<typename ResourceT>
        requires (std::is_base_of_v<Resource, ResourceT>)
    struct ResourceRef {
    private:
        std::weak_ptr<ResourceContext> context;
        ResourceId resourceId = InvalidResourceId;

    public:
        ResourceRef() = default;

        ResourceRef(std::weak_ptr<ResourceContext> context_, ResourceId resourceId_)
            : context(std::move(context_)), resourceId(resourceId_) {
            if (auto ctx = context.lock(); ctx && resourceId != InvalidResourceId) {
                ctx->AddRef(resourceId);
            }
        }

        ResourceRef(const ResourceRef& other)
            : context(other.context), resourceId(other.resourceId) {
            if (auto ctx = context.lock(); ctx && resourceId != InvalidResourceId) {
                ctx->AddRef(resourceId);
            }
        }

        ResourceRef& operator=(const ResourceRef& other) {
            if (this != &other) {
                Reset();
                context = other.context;
                resourceId = other.resourceId;
                if (auto ctx = context.lock(); ctx && resourceId != InvalidResourceId) {
                    ctx->AddRef(resourceId);
                }
            }
            return *this;
        }

        ResourceRef(ResourceRef&& other) noexcept
            : context(std::move(other.context)), resourceId(other.resourceId) {
            other.resourceId = InvalidResourceId;
        }

        ResourceRef& operator=(ResourceRef&& other) noexcept {
            if (this != &other) {
                Reset();
                context = std::move(other.context);
                resourceId = other.resourceId;
                other.resourceId = InvalidResourceId;
            }
            return *this;
        }

        ~ResourceRef() {
            Reset();
        }

        void Reset() {
            if (auto ctx = context.lock(); ctx && resourceId != InvalidResourceId) {
                ctx->Release(resourceId);
            }
            context.reset();
            resourceId = InvalidResourceId;
        }

        bool IsValid() const {
            return !context.expired() && resourceId != InvalidResourceId && Get() != nullptr;
        }

        explicit operator bool() const { return IsValid(); }

        ResourceT* Get() const {
            if (auto ctx = context.lock(); ctx && resourceId != InvalidResourceId) {
                return ctx->Get<ResourceT>(resourceId);
            }
            return nullptr;
        }

        ResourceT* operator->() const { return Get(); }
        ResourceT& operator*() const { return *Get(); }
        ResourceId GetId() const { return resourceId; }
    };
}