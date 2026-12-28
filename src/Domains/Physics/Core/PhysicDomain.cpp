#include "Domains/Physics/Core/PhysicDomain.h"
#include "Systems/Time/TimeSystem.h"

using namespace Physic;

void PhysicDomain::Sort() {
    if (!needSort) return;

    std::stable_sort(simulators.begin(), simulators.end(),
        [](const std::unique_ptr<IPhysicSimulator>& a,
            const std::unique_ptr<IPhysicSimulator>& b) {
            return a->GetLayer() < b->GetLayer();
        });

    needSort = false;
}

void PhysicDomain::StartDomain() {
    Sort();
    
    auto& timeSystem = GetRequired<TimeSystem>();
    for (auto& simulator : simulators) {
        simulator->SetBodyRegistry(&bodyRegistry);
        simulator->SetTimeSystem(&timeSystem);
        simulator->SetEventBus(&eventBus);
        simulator->StartSimulation();
    }
    isStarted = true;
}

void PhysicDomain::BeginFrameDomain() {
    auto& bus = GetEventBus();
    bus.DispatchBeginFrame();
    bus.ClearEvents();

    Sort();

    for (auto& simulator : simulators) {
        simulator->BeginFrameSimulation();
    }
}

void PhysicDomain::EndFrameDomain() {
    Sort();

    for (auto it = simulators.rbegin(); it != simulators.rend(); it++) {
        (*it)->EndFrameSimulation();
    }

    GetEventBus().DispatchEndFrame();
}

void PhysicDomain::DestroyDomain() {
    Sort();

    for (auto it = simulators.rbegin(); it != simulators.rend(); it++) {
        (*it)->DestroySimulation();
    }
    GetEventBus().ClearAll();
}