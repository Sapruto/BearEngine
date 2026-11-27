# Engine Architecture Overview

A modern **C++20 multi-paradigm game engine** built around zero-RTTI compile-time type identification, cache-friendly data pools, and decoupled lifecycle orchestration.

---

## Core Architectural Pillars

* **Zero Standard RTTI (`-fno-rtti` friendly):** No `dynamic_cast` or `typeid`. All systems, models, and behaviours are resolved via compile-time FNV-1a hashes, string literals, or static inheritance tables.
* **Multi-Paradigm Scene Model:** Entities (`Object`) can simultaneously combine **Data-Oriented ECS pools** (`DataPool<T>`), **Unity-like component scripts** (`MonoBehaviourT`), and **hierarchical graphs** (`HierarchySystem`) within the same scene.
* **Deterministic Lifecycle & RAII:** Strict frame execution phases (`BeginFrame` $\rightarrow$ `Theater::Update` $\rightarrow$ `EndFrame`), deferred entity/component destruction to prevent mid-frame iterator invalidation, and pure C++ RAII memory cleanup.
* **Scoped Dependency Injection:** Thread-local `ApplicationContext` and variadic `HasRequired<Deps...>` mixins provide $O(1)$ access to engine services without global singletons or parameter drilling.

---

## High-Level Runtime Flow

```mermaid
flowchart TD
    WL[WorldLoop] --> APP[Systems::Application]
    WL --> DR[Domains::DomainRoot]
    WL --> TH[Scene::Theater]

    TH -->|WorldContext| DR
    TH --> SC[Scene::Scene]

    SC --> OS[ObjectStorage]
    SC --> SMS[SceneModelStorage]
    SC --> HS[HierarchySystem]
    SC --> EB[SceneEventBus]

    OS --> OBJ[Object]
    OBJ --> DC[DataContainer]
    OBJ --> OBM[ObjectBehaviourModel]

    DC -.->|DataKey| DP[Domains::DataPool]
    OBM --> MB[MonoBehaviourT]
```

---

## Module Documentation

| Module | Document | Responsibility |
| :--- | :--- | :--- |
| **`Systems`** |(docs/Systems.md) | Application-level services (`Time`, `Input`, `Resources`), `ApplicationContext`, and `HasRequired<Deps...>` DI. |
| **`World`** |(docs/World.md) | `WorldLoop`, `WorldContext`, `Theater` scene state machine, `ObjectStorage`, `DataPool`, `Behaviours`, and `Signals`. |
| **`ADR`** |(docs/adr/README.md) | Architecture Decision Records documenting key design choices and trade-offs. |

---

## Frame Execution Pipeline

Each tick in `WorldLoop::RunWorld()` executes in a strict, deterministic order:

1. **`application->BeginFrameSystems()`** — polls input, updates delta time, and prepares low-level services.
2. **`domainRoot->BeginFrameDomains()`** — runs pre-scene domain logic over dense `DataPool<T>` arrays.
3. **`theater->UpdateTheater(WorldContext)`** — processes queued scene transitions (`OnSceneUnload` $\rightarrow$ `AwakeScene` $\rightarrow$ `StartScene` $\rightarrow$ `OnSceneLoad`) and ticks the active `Scene`.
4. **`domainRoot->EndFrameDomains()`** — runs post-scene domain logic (physics resolution, transform propagation, render submission).
5. **`application->EndFrameSystems()`** — swaps buffers and finalizes frame-level service state.

---

## Quick Start Example

```cpp
#include "World/WorldLoop.h"
#include "World/Behaviours/MonoBehaviour.h"
#include "Systems/Core/HasRequired.h"

class RotatorScript : public World::Behaviours::MonoBehaviourT<RotatorScript>,
                      public Systems::HasRequired<TimeSystem> {
public:
    void OnBehaviourUpdate() override {
        const float dt = GetRequired<TimeSystem>()->GetDeltaTime();
        // Update rotation using dt...
    }
};

int main() {
    World::WorldLoop world;

    auto scene = std::make_unique<World::Scene::Scene>();
    auto* entity = scene->GetObjects().CreateObject();
    auto* behaviours = entity->AddModel<World::Behaviours::ObjectBehaviourModel>();
    behaviours->Add<RotatorScript>();

    world.GetTheater()->AddScene(std::move(scene));

    world.InitializeWorld();
    while (/* running */) {
        world.RunWorld();
    }
    world.QuitWorld();
    return 0;
}
```