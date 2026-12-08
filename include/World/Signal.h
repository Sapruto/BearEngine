#pragma once

#include <algorithm>
#include <type_traits>
#include <utility>
#include <vector>

namespace World::Signals {
    template<typename Signature> class Delegate;

    template<typename Ret, typename... Args>
    class Delegate<Ret(Args...)> {
        using StubFn = Ret (*)(void*, Args...);

        void* instance = nullptr;
        StubFn stub = nullptr;

    public:
        Delegate() = default;

        template<auto Method, typename T>
        static Delegate Bind(T* instance) noexcept {
            Delegate d;
            d.instance = instance;
            d.stub = [](void* ptr, Args... args) -> Ret {
                return (static_cast<T*>(ptr)->*Method)(std::forward<Args>(args)...);
            };
            return d;
        }

        template<auto Function>
        static Delegate Bind() noexcept {
            Delegate d;
            d.instance = nullptr;
            d.stub = [](void*, Args... args) -> Ret {
                return Function(std::forward<Args>(args)...);
            };
            return d;
        }

        Ret operator()(Args... args) const {
            if constexpr (std::is_void_v<Ret>) {
                if (stub) stub(instance, std::forward<Args>(args)...);
            }
            else {
                return stub ? stub(instance, std::forward<Args>(args)...) : Ret{};
            }
        }

        void* GetInstance() const noexcept { return instance; }
        explicit operator bool() const noexcept { return stub != nullptr; }
        bool operator==(const Delegate&) const noexcept = default;
    };

    template<typename... Args>
    class SingleSignal {
    public:
        using Slot = Delegate<void(Args...)>;

    private:
        Slot slot;

    public:
        void Connect(Slot newSlot) noexcept {
            slot = newSlot;
        }

        template<auto Method, typename T>
        void Connect(T* instance) noexcept {
            slot = Slot::template Bind<Method>(instance);
        }

        template<auto Function>
        void Connect() noexcept {
            slot = Slot::template Bind<Function>();
        }

        template<auto Method, typename T>
        void Disconnect(T* instance) noexcept {
            if (slot == Slot::template Bind<Method>(instance)) {
                slot = {};
            }
        }

        void DisconnectAll(void* instance) noexcept {
            if (slot.GetInstance() == instance) {
                slot = {};
            }
        }

        void Clear() noexcept {
            slot = {};
        }

        bool IsConnected() const noexcept {
            return static_cast<bool>(slot);
        }

        void Emit(Args... args) const {
            slot(args...);
        }
    };

    template<typename... Args>
    class Signal {
    public:
        using Slot = Delegate<void(Args...)>;

    private:
        std::vector<Slot> slots;

    public:
        template<auto Method, typename T>
        void Connect(T* instance) {
            Slot s = Slot::template Bind<Method>(instance);
            if (std::find(slots.begin(), slots.end(), s) == slots.end()) {
                slots.push_back(s);
            }
        }

        template<auto Function>
        void Connect() {
            Slot s = Slot::template Bind<Function>();
            if (std::find(slots.begin(), slots.end(), s) == slots.end()) {
                slots.push_back(s);
            }
        }

        template<auto Method, typename T>
        void Disconnect(T* instance) {
            Slot s = Slot::template Bind<Method>(instance);
            std::erase(slots, s);
        }

        void DisconnectAll(void* instance) {
            std::erase_if(slots, [instance](const Slot& s) {
                return s.GetInstance() == instance;
            });
        }

        void Clear() noexcept {
            slots.clear();
        }

        bool IsConnected() const noexcept {
            return !slots.empty();
        }

        void Emit(Args... args) const {
            for (std::size_t i = 0; i < slots.size(); ++i) {
                slots[i](args...);
            }
        }
    };
}