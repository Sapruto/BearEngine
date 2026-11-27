# `Systems` Module Architecture

The `Systems` module provides the infrastructure for application-level core services (such as `TimeSystem`, `InputSystem`, and `ResourceSystem`). These services are consumed across the entire engine—both by domain systems and by object components (`MonoBehaviour`). This design avoids the pitfalls of classic global singletons, deep dependency-passing chains, and standard C++ RTTI.

---

## 1. Top-Level Structure (`Application` & `ApplicationFabric`)

### `Application` (`Application.h`)
The central registry and owner of all application-level services:
* **Single Instance Guarantee:** Registers and owns each system as a unique instance inside `std::unordered_map<std::string, std::unique_ptr<ISystem>>`.
* **RTTI-Free Identification:** Identifies systems via a compile-time string name (`GetSystemNameStatic()`), eliminating `dynamic_cast` while providing readable names for debugging and logging.
* **Lifecycle Control:** Manages service phases via `StartSystems()`, `BeginFrameSystems()`, `EndFrameSystems()`, and `DestroySystems()`. Registering new systems via `AddSystem<T>()` is strictly restricted to the initialization phase before `StartSystems()` is invoked.

### `ApplicationFabric` (`ApplicationFabric.h`)
The application bootstrapper:
* Instantiates `Application` (`Create()`) and registers all built-in engine services (`SetupApplication()`), such as `ResourceSystem` and `TimeSystem`.

---

## 2. Execution Order & Lifecycle

The `Application` lifecycle is strictly synchronized with the main `WorldLoop`:

### Initialization (`StartSystems`)
* Invoked during `WorldLoop::InitializeWorld()` prior to starting domains and scenes.
* Locks system registration (`isStart = true`) and sequentially calls `StartSystem()` on all registered services.

### Main Game Loop (`BeginFrameSystems` / `EndFrameSystems`)
1. **Frame Start:** `application->BeginFrameSystems()` runs at the very beginning of `RunWorld()` before domain and scene updates.
2. **Frame End:** `application->EndFrameSystems()` runs at the very end of `RunWorld()` after scene and domain logic completes.

### Shutdown (`DestroySystems`)
* Invoked during `WorldLoop::QuitWorld()` after the theater and domains are torn down, releasing all system resources via `DestroySystem()`.

---

## 3. Creating Systems (`ISystem` & `BaseSystem`)

All system services adhere to the contracts defined in `ISystem.h`:
* **`ISystem`:** The base interface for engine services. Declares virtual lifecycle hooks (`StartSystem`, `BeginFrameSystem`, `EndFrameSystem`, `DestroySystem`) and the pure virtual `GetSystemName()`.
* **`NamedSystemType<T>`:** A C++20 concept enforcing inheritance from `ISystem` and the presence of a static `GetSystemNameStatic()` method.
* **`BaseSystem<Derived>`:** A CRTP helper wrapper over `ISystem` that enforces `GetSystemNameStatic()` at compile time (`static_assert`) and automatically implements `GetSystemName()`.

```cpp
class InputSystem : public Systems::BaseSystem<InputSystem> {
public:
    static constexpr std::string_view GetSystemNameStatic() { return "InputSystem"; }

    void StartSystem() override { /* Initialize input devices */ }
    void BeginFrameSystem() override { /* Poll input state */ }
};
```

---

## 4. Context & Dependency Injection (`ApplicationContext` & `HasRequired`)

To eliminate cascading `Application*` parameter passing (`WorldLoop` $\rightarrow$ `Theater` $\rightarrow$ `Scene` $\rightarrow$ `ObjectStorage` $\rightarrow$ `Object` $\rightarrow$ `Behaviours` $\rightarrow$ `MonoBehaviour`) without resorting to mutable global state, the engine uses `ApplicationContext` and `HasRequired`.

### `ApplicationContext` (`ApplicationContext.h`)
A thread-safe (`thread_local`) holder pointing to the active `Application` instance:
* **Singleton Alternative:** Ensures thread isolation, supports multiple independent `Application` instances (e.g., in unit tests or editor viewports), and enforces deterministic lifetimes.
* **RAII Scoping (`ApplicationContext::Scope`):** Binds the active `Application` upon entering scope and automatically restores the previous context on exit. Non-copyable and non-movable.

### `HasRequired<Deps...>` (`HasRequired.h`)
A variadic CRTP/mixin base class for declarative dependency resolution in any engine class (domains, `MonoBehaviour`, scene events, etc.):
* **Syntax:** Inherit from `public Systems::HasRequired<Args...>`, listing the required system types as template arguments.
* **Automatic Resolution:** During construction, `HasRequired` queries `ApplicationContext::Get()` and caches pointers to the requested services inside `std::tuple<Deps*...>`.
* **Zero-Overhead Access:** Inside class methods, dependencies are retrieved via `GetRequired<SystemT>()` in $O(1)$ time with zero map lookups and compile-time verification that `SystemT` was declared in the dependency list.

```cpp
class PlayerMovement : public MonoBehaviourT<PlayerMovement>,
                       public Systems::HasRequired<TimeSystem, InputSystem> {
public:
    void OnBehaviourUpdate() override {
        float dt = GetRequired<TimeSystem>()->GetDeltaTime();
        auto* input = GetRequired<InputSystem>();
    }
};
```

---

## 5. Developer Guidelines (Best Practices)

1. **Always Use `BaseSystem`:** Inherit new services from `Systems::BaseSystem<YourSystem>` and define `static constexpr std::string_view GetSystemNameStatic()` to keep the module RTTI-free.
2. **Centralize Registration:** Register all engine services inside `ApplicationFabric::SetupApplication()` before `StartSystems()` is called.
3. **Declare Dependencies via `HasRequired`:** Inherit from `public Systems::HasRequired<SystemA, SystemB>` and access services via `GetRequired<SystemA>()` instead of storing manual pointers.
4. **Enforce `ApplicationContext::Scope`:** Any instantiation or execution of types inheriting from `HasRequired` must occur within an active `ApplicationContext::Scope`.