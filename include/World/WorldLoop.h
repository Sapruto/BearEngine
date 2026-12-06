#pragma once

#include "Systems/Core/Application.h"
#include "Systems/Core/ApplicationFabric.h"
#include "Domains/Core/DomainRoot.h"

#include "Scene/Theater.h"
#include "WorldContext.h"

#include <memory>

namespace World {
    class WorldLoop {
    private:
        std::unique_ptr<Systems::Application> application;
        std::unique_ptr<Domains::DomainRoot> domainRoot;
        std::unique_ptr<Scene::Theater> theater;

        WorldContext GetContext() {
            return WorldContext(*application, *domainRoot);
        }

    public:
        WorldLoop()
        : domainRoot(std::make_unique<Domains::DomainRoot>()),
        theater(std::make_unique<Scene::Theater>())
        {
            application = Systems::ApplicationFabric::Create();
        }

        void InitializeWorld() {
            application->StartSystems();
            domainRoot->StartDomains();
            theater->StartTheater(GetContext());
        }

        void RunWorld() {
            application->BeginFrameSystems();
            domainRoot->BeginFrameDomains();

            theater->UpdateTheater(GetContext());

            domainRoot->EndFrameDomains();
            application->EndFrameSystems();
        }
        
        void QuitWorld() {
            theater->DestroyTheater(GetContext());
            domainRoot->DestroyDomains();
            application->DestroySystems();
        }

        Systems::Application& GetApplication() { return *application; }
        Domains::DomainRoot& GetDomainRoot() { return *domainRoot; }
        Scene::Theater& GetTheater() { return *theater; }

        const Systems::Application& GetApplication() const { return *application; }
        const Domains::DomainRoot& GetDomainRoot() const { return *domainRoot; }
        const Scene::Theater& GetTheater() const { return *theater; }
    };
}