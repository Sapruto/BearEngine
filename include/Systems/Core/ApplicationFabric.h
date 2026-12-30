#pragma once

#include "Application.h"

#include "../Resource/ResourceSystem.h"
#include "../Time/TimeSystem.h"

#include <memory>

namespace Systems {
    class ApplicationFabric {
    public:
        static void SetupApplication(Application* application) {
            if (!application) return;

            application->AddSystem<Resources::ResourceSystem>();
            application->AddSystem<TimeSystem>();
        }

        static std::unique_ptr<Application> Create() {
            std::unique_ptr<Application> application = std::make_unique<Application>();
            
            ApplicationFabric::SetupApplication(application.get());

            return application;
        }
    };
}