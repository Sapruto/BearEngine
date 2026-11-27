#pragma once

#include "Systems/Core/Application.h"
#include "Domains/Core/DomainRoot.h"

namespace World {
    struct WorldContext {
        Systems::Application& application;
        Domains::DomainRoot& domainRoot;

        WorldContext(Systems::Application& application_, Domains::DomainRoot& domainRoot_) :
            application(application_), domainRoot(domainRoot_) {}
    };
}