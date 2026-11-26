#pragma once

#include <cassert>

namespace Systems {
    class Application;

    class ApplicationContext {
    private:
        inline static thread_local Application* current = nullptr;

    public:
        class [[nodiscard]] Scope {
        private:
            Application* previous;

        public:
            explicit Scope(Application* app) noexcept : previous(current) {
                current = app;
            }

            ~Scope() noexcept {
                current = previous;
            }

            Scope(const Scope&) = delete;
            Scope& operator=(const Scope&) = delete;
            Scope(Scope&&) = delete;
            Scope& operator=(Scope&&) = delete;
        };

        [[nodiscard]] static Application* TryGet() noexcept {
            return current;
        }

        [[nodiscard]] static Application& Get() noexcept {
            assert(current != nullptr && "ApplicationContext is not set in this thread!");
            return *current;
        }
    };
}