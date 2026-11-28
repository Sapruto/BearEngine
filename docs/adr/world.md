# `World` Module Architecture

The `World` module acts as the root container and runtime orchestrator of the engine. It is designed as a multi-paradigm architecture capable of combining Data-Oriented ECS-like processing, Unity-style component scripts, and hierarchical node structures within a single scene—completely free of standard C++ RTTI.

---

## 1. Top-Level Structure (`WorldLoop` & `WorldContext`)

`WorldLoop` encapsulates the core pillars of the simulation and exposes a clean top-level lifecycle API (`InitializeWorld`, `RunWorld`, `QuitWorld`) without direct knowledge of individual scenes:

* **`Application` (`Systems`):** Low-level engine services (time, input, resource management).
* **`DomainRoot` (`Domains`):** The registry and execution pipeline of global data-processing systems (analogous to ECS systems) operating over contiguous data pools.
* **`Theater` (`Scene`):** The scene manager. Owns all loaded `Scene` instances, isolates scene transitions from `WorldLoop`, and coordinates scene load/unload notifications with `DomainRoot`.
* **`WorldContext` (`WorldContext.h`):** A lightweight context structure (`Systems::Application&`, `Domains::DomainRoot&`) passed by `WorldLoop` into `Theater` during lifecycle calls so `Theater` can notify domains of scene transitions without storing raw pointers or requiring `friend` coupling.

---

## 2. Execution Order & Lifecycle

`WorldLoop` enforces a deterministic initialization, frame update, and teardown sequence across all subsystems.

### Initialization (`InitializeWorld`)
1. `application->StartSystems()` — initializes low-level engine services.
2. `theater->StartTheater(GetContext())` — selects the initial scene (defaulting to the first registered scene if none was explicitly queued), runs `AwakeScene()` $\rightarrow$ `StartScene()`, and notifies domains via `domainRoot.OnSceneLoad(*currentScene)`.
3. `domainRoot->StartDomains()` — initializes domain systems.

### Main Game Loop (`RunWorld`)
1. **Frame Start:** `application->BeginFrameSystems()` $\rightarrow$ `domainRoot->BeginFrameDomains()`.
2. **Theater & Scene Update:** `theater->UpdateTheater(GetContext())`:
   * **Deferred Scene Transition:** If `ChangeCurrentScene()` was called during the previous frame, `Theater` executes `SwapToNextScene()` cleanly at the start of the tick: calls `domainRoot.OnSceneUnload(*currentScene)`, switches `currentScene` to `nextScene`, runs `AwakeScene()` and `StartScene()` on the new scene, and triggers `domainRoot.OnSceneLoad(*currentScene)`.
   * **Active Scene Tick:** Calls `currentScene->UpdateScene()`.
3. **Frame End:** `domainRoot->EndFrameDomains()` $\rightarrow$ `application->EndFrameSystems()`.

### Shutdown (`QuitWorld`)
1. `theater->DestroyTheater(GetContext())` — unloads the active scene (`domainRoot.OnSceneUnload`), triggers logical `DestroyScene()` callbacks, and releases all scene memory via RAII (`scenes.clear()`).
2. `domainRoot->DestroyDomains()` — tears down domain systems and pools.
3. `application->DestroySystems()` — releases application-level resources.

---

## 3. Scene, Theater & Paradigm Models (`Scene` & `Models`)

### `Theater` (`Scene/Theater.h`)
`Theater` acts as a self-contained scene state machine:
* **Deferred Switching (`nextScene`):** Calling `ChangeCurrentScene(Scene*)` queues the transition into `nextScene` rather than mutating `currentScene` mid-frame, preventing use-after-free bugs when scripts trigger level changes inside `UpdateScene()`.
* **Non-Destructive Scene Unloading:** Switching away from a scene invokes `OnSceneUnload` in `DomainRoot` without destroying the `Scene` instance, preserving its state in memory for fast restoration unless explicitly removed via `RemoveScene()`.

### `Scene` (`Scene/Scene.h`)
A `Scene` acts as a container for entities and paradigm processors:
* **`ObjectStorage`:** Slot-based `O(1)` storage (`freeIndices`) owning all `Object` instances in the scene, featuring deferred destruction (`pendingDestroy` + `SetLocked`) to prevent iterator invalidation or self-destruction crashes during frame updates.
* **`SceneEventBus`:** Event dispatcher for scene-level hooks (`OnAwakeScene`, `OnStartScene`, `OnUpdateScene`, `OnDestroyScene`, `OnAddObject`, `OnRemoveObject`).
* **`SceneModelStorage`:** Singleton-per-type storage holding active `SceneModel` processors.
* **`HierarchySystem`:** Poly-hierarchical graph tracking parent-child relationships within the scene.

### Paradigm Extension Mechanism (`Models/`)
The `Models` layer decouples entity attachments from batch processing so multiple architectural paradigms can coexist on the same `Object`:
* **`ObjectModel` & `SceneModel` Pairs:** Every paradigm consists of an `IObjectModel` (attached to individual `Object` instances) and a matching `ISceneModel` (registered in `Scene` to batch-process those models).
* **Compile-Time RTTI-Free Routing:** `ModelTraits.h` generates deterministic 64-bit FNV-1a type hashes at compile time. `SceneModelT<TObjectModel>` shares its `ModelTypeId` with `TObjectModel`, allowing `Scene` to route `ADD_MODEL` and `REMOVE_MODEL` signals directly to the corresponding `ISceneModel` in $O(\log N)$ without `dynamic_cast`.

---

## 4. Implemented Paradigms (`Data` & `Behaviours`)

### 1. `Data/` (ECS-Oriented Paradigm)
Designed for cache-friendly, data-oriented batch processing (`DataTag`, `DataContainer`, `DataPool<T>`):
* **`DataPool<T>`:** A sparse-set / slot-map container storing contiguous `std::vector<T>` arrays addressed by generational `DataId` handles (`O(1)` lookup, swap-and-pop removal, safe handle validation).
* **`DataContainer`:** An `ObjectModel` attached to an `Object` holding lightweight `DataKey` references (`PoolId` + `DataId`) to its components across domains.
* **Best Practice:** Implement domains in `DomainRoot` as owners of `DataPool<T>` instances to iterate over dense arrays directly during `BeginFrameDomains()` / `EndFrameDomains()`.

### 2. `Behaviours/` (Unity-Like Component Paradigm)
An object-oriented scripting layer providing standard lifecycle hooks (`OnBehaviourAwake`, `OnBehaviourStart`, `OnBehaviourUpdate`, `OnBehaviourDestroy`) via `ObjectBehaviourModel` and `SceneBehaviourModel`:
* **`BehaviourTraits.h`:** Compile-time type metadata generator (`BehaviourId`) that computes a 64-bit type hash and records a static array of ancestor `BehaviourTypeId`s without RTTI or heap allocations.
* **`MonoBehaviourT<Derived, Base>` (CRTP):** Automatically detects which lifecycle hooks a script overrides at compile time (storing them as bitflags) and builds the inheritance chain for both exact (`Get<T>()`, `GetAll<T>()`) and polymorphic (`GetDerived<T>()`, `GetAllDerived<T>()`, `IsA<Base>()`) queries.
* **`ObjectBehaviourModel`:** Manages all `MonoBehaviour` instances on an `Object`. Uses an aggregated bitmask (`combinedMask`) to skip empty update passes in a single check, supports safe deferred removal (`pendingRemove`) when scripts destroy themselves mid-frame, and delegates execution sequencing to `General::Ordering::Ordering<BehaviourId>`.
* **Customizable Execution Ordering:** By default, scripts execute in zero-overhead insertion order. When custom ordering rules (`OrderingConfig`) are configured via `SetOrdering()` or `AddOrder()`, `ObjectBehaviourModel` lazily computes and caches an index permutation (`orderIndecies`) on demand—supporting arbitrary type prioritization as well as configurable policies (`AppendAtEnd`, `Reject`, `Ignore`) for unspecified script types.
* **Rule:** User scripts must always inherit from `MonoBehaviourT<Derived>` (or `MonoBehaviourT<Derived, Base>` when subclassing another script) so lifecycle bitmasks and type hierarchies are generated properly.

---

## 5. Supporting Subsystems

### Zero-Allocation Signals (`Signal.h`)
* Lightweight callback mechanism (`Delegate`, `SingleSignal`, `Signal`) used to decouple engine layers without circular header dependencies.
* `Delegate` fits in **16 bytes** with zero dynamic heap allocations.
* **Core Role:** `Object` and `ObjectStorage` emit signals on entity/model creation and removal, enabling `Scene` to automatically register and unregister models in `SceneModelStorage`.

### Poly-Hierarchy (`Hierarchy/`)
* Implemented as a Directed Acyclic Graph (DAG) scoped to each `Scene`.
* Unlike a strict single-parent tree, an `Object` can have **multiple parents** and **multiple children** simultaneously.
* Supports arbitrary-depth traversal and queries in both directions (ancestors and descendants).

### Builders & Prefabs (`Creation/` & `Prefabs/`)
* **`Creation/` *(Beta)*:** Declarative fluent builders (`ObjectBuilder`, `DataBuilder`, `BehaviourBuilder`) for clean, JSON-like entity construction.
* **`Prefabs/` *(In Development)*:** Template definitions (`Prefab`, `PrefabSystem`) for cloning and instantiating reusable entity hierarchies.

---

## 6. Developer Guidelines (Best Practices)

1. **No Standard RTTI:** Never use `typeid` or `dynamic_cast`. Rely on `ModelTraits` and `BehaviourTraits` for compile-time type identification.
2. **Always Inherit from `MonoBehaviourT`:** Subclass `MonoBehaviourT<MyScript>` (or `MonoBehaviourT<Child, Parent>`) rather than raw `MonoBehaviour`.
3. **Prefer `DataPool<T>` for Hot Paths:** Use `Domain` + `DataPool<T>` for high-count, homogeneous data (transforms, physics, rendering) and reserve `MonoBehaviour` for high-level gameplay logic.
4. **Rely on RAII for Memory Cleanup:** Use `OnBehaviourDestroy()` / `DestroyScene()` strictly for logical gameplay teardown (unsubscribing events, triggering effects); let C++ destructors handle memory deallocation.