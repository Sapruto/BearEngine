# Архитектура модуля `Systems`

Модуль `Systems` реализует инфраструктуру глобальных сервисов движка («синглтонов» уровня приложения, таких как `TimeSystem`, `InputSystem`, `ResourceSystem`). Эти сервисы необходимы многим подсистемам движка — как доменным системам, так и объектным компонентам (`MonoBehaviour`). Архитектура позволяет избежать проблем классических глобальных синглтонов, каскадного пробрасывания зависимостей через иерархию классов и использования стандартного C++ RTTI.

---

## 1. Структура верхнего уровня (`Application` и `ApplicationFabric`)

### `Application` (`Application.h`)
Центральный реестр и владелец всех системных сервисов приложения:
* **Единственность экземпляра:** Хранит и регистрирует все системы в единственном экземпляре в `std::unordered_map<std::string, std::unique_ptr<ISystem>>`.
* **Идентификация без RTTI:** Для обхода RTTI и `dynamic_cast` используется строковое имя системы (`GetSystemNameStatic()`), которое также служит для удобной отладки и логирования.
* **Контроль жизненного цикла:** Управляет фазами работы сервисов через методы `StartSystems()`, `BeginFrameSystems()`, `EndFrameSystems()` и `DestroySystems()`. Регистрация новых систем через `AddSystem<T>()` допускается только до вызова `StartSystems()`.

### `ApplicationFabric` (`ApplicationFabric.h`)
Фабрика инициализации приложения:
* Создает экземпляр `Application` (`Create()`) и регистрирует в нем все доступные системы движка (`SetupApplication()`), такие как `ResourceSystem`, `TimeSystem` и др.

---

## 2. Жизненный цикл систем (`Execution Order`)

Жизненный цикл `Application` строго синхронизирован с циклом мира (`World`):

### Инициализация (`StartSystems`)
* Вызывается при старте мира (`InitializeWorld`) до инициализации сцен и доменов.
* Блокирует дальнейшее добавление новых систем (`isStart = true`) и последовательно вызывает `StartSystem()` у всех зарегистрированных сервисов.

### Игровой цикл (`BeginFrameSystems` / `EndFrameSystems`)
1. **Начало кадра:** `application->BeginFrameSystems()` вызывается в самом начале `RunWorld()` до обновления доменов и сцены.
2. **Завершение кадра:** `application->EndFrameSystems()` вызывается в самом конце `RunWorld()` после завершения логики сцены и доменов.

### Завершение работы (`DestroySystems`)
* Вызывается при уничтожении мира (`QuitWorld`) после очистки сцены и доменов, освобождая системные ресурсы через `DestroySystem()`.

---

## 3. Создание систем (`ISystem` и `BaseSystem`)

Все системные сервисы строятся на базе контрактов из `ISystem.h`:
* **`ISystem`:** Базовый интерфейс для создания новых систем. Определяет виртуальные методы жизненного цикла (`StartSystem`, `BeginFrameSystem`, `EndFrameSystem`, `DestroySystem`) и чистый виртуальный метод `GetSystemName()`.
* **`NamedSystemType<T>`:** C++20 концепт, проверяющий наследование от `ISystem` и наличие статического метода `GetSystemNameStatic()`.
* **`BaseSystem<Derived>`:** Вспомогательная CRTP-обертка над `ISystem`, которая на этапе компиляции (`static_assert`) проверяет наличие `GetSystemNameStatic()` и автоматически реализует `GetSystemName()`.

```cpp
class InputSystem : public Systems::BaseSystem<InputSystem> {
public:
    static constexpr std::string_view GetSystemNameStatic() { return "InputSystem"; }

    void StartSystem() override { /* Инициализация */ }
    void BeginFrameSystem() override { /* Опрос устройств ввода */ }
};
```

---

## 4. Контекст и внедрение зависимостей (`ApplicationContext` и `HasRequired`)

Чтобы избежать каскадного пробрасывания указателя на `Application` через множество уровней вложенности (`World` → `Theater` → `Scene` → `ObjectStorage` → `Object` → `ModelStorage` → `Behaviours` → `MonoBehaviour`) и при этом не прибегать к классическим глобальным синглтонам, используются `ApplicationContext` и `HasRequired`.

### `ApplicationContext` (`ApplicationContext.h`)
Потокобезопасный (`thread_local`) держатель указателя на активный экземпляр `Application`:
* **Решение проблем синглтонов:** Обеспечивает изоляцию потоков, поддержку нескольких независимых экземпляров `Application` (например, в тестах или редакторе) и детерминированное время жизни.
* **RAII-управление (`ApplicationContext::Scope`):** Устанавливает активный `Application` при входе в область видимости и автоматически восстанавливает предыдущий при выходе. Защищен от копирования и перемещения.

### `HasRequired<Deps...>` (`HasRequired.h`)
Наследуемый шаблонный миксин для декларативного получения зависимостей в любом классе (доменной системе, `MonoBehaviour` и др.):
* **Синтаксис:** Класс наследуется от `public Systems::HasRequired<Args...>`, где в `Args` через запятую перечисляются типы нужных систем.
* **Автоматическое разрешение:** При конструировании `HasRequired` самостоятельно обращается к `ApplicationContext::Get()` и кэширует указатели на запрошенные системы в `std::tuple<Deps*...>`.
* **Доступ без оверхеда:** Внутри кода класса нужная система запрашивается напрямую через `GetRequired<SystemT>()` за $O(1)$ без поиска в мапах и с проверкой на этапе компиляции, что `SystemT` был указан в списке зависимостей.

```cpp
class PlayerMovement : public MonoBehaviourT<PlayerMovement>,
                       public Systems::HasRequired<TimeSystem, InputSystem> {
public:
    void Update() override {
        float dt = GetRequired<TimeSystem>()->GetDeltaTime();
        auto* input = GetRequired<InputSystem>();
    }
};
```

---

## 5. Сводка правил для разработчиков (Best Practices)

1. **Использование `BaseSystem`:** При создании новой системы наследуйтесь от `Systems::BaseSystem<YourSystem>` (реализующего `ISystem`) и определяйте `static constexpr std::string_view GetSystemNameStatic()` для работы без RTTI.
2. **Регистрация в `ApplicationFabric`:** Все системные сервисы движка регистрируются централизованно в `ApplicationFabric::SetupApplication()` до вызова `StartSystems()`.
3. **Зависимости через `HasRequired`:** Для доступа к системам внутри компонентов и доменов используйте наследование `public Systems::HasRequired<SystemA, SystemB>` и вызов `GetRequired<SystemA>()`.
4. **Соблюдение `ApplicationContext::Scope`:** Любое создание или обновление сущностей, использующих `HasRequired`, должно выполняться в рамках активного `ApplicationContext::Scope`.