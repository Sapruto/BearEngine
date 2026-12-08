#pragma once

#include "ReflectableStorage.h"

#include <cassert>

namespace Serialization::Meta {
    class ReflectableContext {
    private:
        inline static thread_local ReflectableStorage* current = nullptr;

    public:
        class [[nodiscard]] Scope {
        private:
            ReflectableStorage* previous;

        public:
            explicit Scope(ReflectableStorage* storage) noexcept : previous(current) {
                current = storage;
            }

            ~Scope() noexcept {
                current = previous;
            }

            Scope(const Scope&) = delete;
            Scope& operator=(const Scope&) = delete;
            Scope(Scope&&) = delete;
            Scope& operator=(Scope&&) = delete;
        };

        [[nodiscard]] static ReflectableStorage* TryGet() noexcept {
            return current;
        }

        [[nodiscard]] static ReflectableStorage& Get() noexcept {
            assert(current != nullptr && "ReflectableStorage::Scope is not set in this thread");
            return *current;
        }
    };
}