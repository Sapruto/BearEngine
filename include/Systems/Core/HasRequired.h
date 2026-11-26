#pragma once

#include "ISystem.h"
#include "Application.h"
#include "ApplicationContext.h"
#include <tuple>
#include <cassert>

namespace Systems {
    template<NamedSystemType... Deps>
    class HasRequired {
    private:
        std::tuple<Deps*...> dependencies{};

    protected:
        HasRequired() {
            Application& app = ApplicationContext::Get();
            ((std::get<Deps*>(dependencies) = app.GetSystemOfType<Deps>()), ...);
        }

        template<NamedSystemType T>
            requires (std::same_as<T, Deps> || ...)
        [[nodiscard]] T& GetRequired() const noexcept {
            T* ptr = std::get<T*>(dependencies);
            assert(ptr != nullptr && "System is null or already destroyed!");
            return *ptr;
        }

        template<NamedSystemType T>
            requires (std::same_as<T, Deps> || ...)
        [[nodiscard]] T* GetOptional() const noexcept {
            return std::get<T*>(dependencies);
        }
    };
}