#pragma once

#include "Logger/Logger.h"
#include "Systems/Core/Application.h"
#include "Systems/Core/ApplicationFabric.h"
#include "Domains/Core/DomainRoot.h"

#include "Scene/Theater.h"

#include <stdexcept>
#include <memory>

namespace World {
    class Runtime {
    private:
        std::unique_ptr<Application> application;
        std::unique_ptr<Domains::DomainRoot> domainRoot;
        std::unique_ptr<Scene::Theater> theater;

        Scene::Scene* GetCurrentScene() {
            Scene::Scene* currentScene = theater->GetCurrentScene();
            if (!currentScene) {
                Logging::LoggerFacade::Fatal("No current scene");
                throw std::runtime_error("No current scene");
            }
            return currentScene;
        }

    public:
        Runtime()
        : domainRoot(std::make_unique<Domains::DomainRoot>()),
        theater(std::make_unique<Scene::Theater>())
        {
            application = ApplicationFabric::Create();
            theater->SetDomainRoot(domainRoot.get());
        }

        void StartWorld() {
            Scene::Scene* currentScene = GetCurrentScene();

            application->StartSystems();

            currentScene->AwakeScene();

            domainRoot->InitializeDomains();

            domainRoot->StartDomains();

            currentScene->StartScene();
        }

        void UpdateWorld() {
            Scene::Scene* currentScene = GetCurrentScene();

            if (theater->IsChangedScene()) {
                theater->WorldSeeYouChange();
                currentScene = theater->GetCurrentScene();

                currentScene->AwakeScene();

                currentScene->StartScene();
            }

            application->BeginFrameSystems();
            domainRoot->BeginFrameDomains();

            currentScene->UpdateScene();

            domainRoot->EndFrameDomains();
            application->EndFrameSystems();
        }
        
        void DestroyWorld() {
            Scene::Scene* currentScene = GetCurrentScene();

            currentScene->DestroyScene();
            domainRoot->DestroyDomains();
            application->DestroySystems();
        }

        Application* GetApplication() const { return application.get(); }
        Domains::DomainRoot* GetDomainRoot() const { return domainRoot.get(); }
        Scene::Theater* GetTheater() const { return theater.get(); }
    };
}