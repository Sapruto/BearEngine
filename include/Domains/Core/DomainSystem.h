#pragma once

#include "World/Scene/Scene.h"

namespace Domains {
    class IDomainSystem {
    public:
        virtual ~IDomainSystem() = default;
        
        virtual void StartDomain() {}
        virtual void BeginFrameDomain() {}
        virtual void EndFrameDomain() {}
        virtual void DestroyDomain() {}

        virtual void OnSceneLoad([[maybe_unused]] World::Scene::Scene& newScene) {}
        virtual void OnSceneUnload([[maybe_unused]] World::Scene::Scene& oldScene) {}
    };
}