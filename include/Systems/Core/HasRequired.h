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
        T* GetRequired() const {
            return std::get<T*>(dependencies);
        }
    };
}