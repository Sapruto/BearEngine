#pragma once

#include "ClassTranslator.h"
#include "FieldTranslator.h"

#include <cassert>

namespace Serialization::Parsing {
    class TranslationContext {
    private:
        inline static thread_local ClassTranslator* currentClassTranslator = nullptr;
        inline static thread_local FieldTranslator* currentFieldTranslator = nullptr;

    public:
        class [[nodiscard]] Scope {
        private:
            ClassTranslator* previousClassTranslator;
            FieldTranslator* previousFieldTranslator;

        public:
            Scope(ClassTranslator* classTranslator, FieldTranslator* fieldTranslator) noexcept
                : previousClassTranslator(currentClassTranslator),
                    previousFieldTranslator(currentFieldTranslator) {
                currentClassTranslator = classTranslator;
                currentFieldTranslator = fieldTranslator;
            }

            ~Scope() noexcept {
                currentClassTranslator = previousClassTranslator;
                currentFieldTranslator = previousFieldTranslator;
            }

            Scope(const Scope&) = delete;
            Scope& operator=(const Scope&) = delete;
            Scope(Scope&&) = delete;
            Scope& operator=(Scope&&) = delete;
        };

        [[nodiscard]] static ClassTranslator* TryGetClassTranslator() noexcept {
            return currentClassTranslator;
        }

        [[nodiscard]] static ClassTranslator& GetClassTranslator() noexcept {
            assert(currentClassTranslator != nullptr && "TranslationContext::Scope (ClassTranslator) is not set in this thread");
            return *currentClassTranslator;
        }

        [[nodiscard]] static FieldTranslator* TryGetFieldTranslator() noexcept {
            return currentFieldTranslator;
        }

        [[nodiscard]] static FieldTranslator& GetFieldTranslator() noexcept {
            assert(currentFieldTranslator != nullptr && "TranslationContext::Scope (FieldTranslator) is not set in this thread");
            return *currentFieldTranslator;
        }
    };
}