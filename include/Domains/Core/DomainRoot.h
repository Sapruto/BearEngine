#pragma once

#include "DomainSystem.h"
#include "Systems/Core/HasRequired.h"

#include <vector>
#include <memory>

namespace Domains {
    class DomainRoot {
    private:
        std::vector<std::unique_ptr<IDomainSystem>> domainSystems;

    public:
        DomainRoot() = default;

        template<typename T, typename... Args>
        T* AddDomainSystem(Args&&... args) {
            static_assert(std::is_base_of<IDomainSystem, T>::value, "T must be derived from IDomainSystem");

            auto domainSystem = std::make_unique<T>(std::forward<Args>(args)...);
            T* raw = domainSystem.get();
            domainSystems.push_back(std::move(domainSystem));
            return raw;
        }

        void StartDomains() {
            for (auto& domainSystem : domainSystems) {
                domainSystem->StartDomain();
            }
        }

        void BeginFrameDomains() {
            for (auto& domainSystem : domainSystems) {
                domainSystem->BeginFrameDomain();
            }
        }

        void EndFrameDomains() {
            for (auto& domainSystem : domainSystems) {
                domainSystem->EndFrameDomain();
            }
        }

        void DestroyDomains() {
            for (auto& domainSystem : domainSystems) {
                domainSystem->DestroyDomain();
            }
        }

        void OnSceneLoad(World::Scene::Scene& scene) {
            for (auto& domainSystem : domainSystems) {
                domainSystem->OnSceneLoad(scene);
            }
        }

        void OnSceneUnload(World::Scene::Scene& scene) {
            for (auto& domainSystem : domainSystems) {
                domainSystem->OnSceneUnload(scene);
            }
        }

        const std::vector<std::unique_ptr<IDomainSystem>>& GetAllDomains() const { return domainSystems; }
    };
}