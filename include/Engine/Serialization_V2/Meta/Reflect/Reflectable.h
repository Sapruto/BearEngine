#pragma once

#include "../Classes/IClass.h"
#include "../MetaStorage.h"
#include "ReflectableContext.h"
#include "ReflectableConcept.h"

namespace Serialization::Meta {
    class ReflectableTag {};

    template<typename Derived>
    class ReflectableT : public ReflectableTag {
    private:
        static const IMetaClass* GetStaticMeta() {
            static const IMetaClass* meta = GetMetaStorage().GetDesc<Derived>();
            return meta;
        }

        void RegisterSelf() {
            if (auto* ctx = ReflectableContext::TryGet()) {
                ctx->Add(GetStaticMeta(), static_cast<Derived*>(this));
            }
        }

        void UnregisterSelf() noexcept {
            if (auto* ctx = ReflectableContext::TryGet()) {
                ctx->Remove(GetStaticMeta(), static_cast<Derived*>(this));
            }
        }

    protected:
        ReflectableT() {
            static_assert(std::is_base_of_v<ReflectableT, Derived>, "Derived must inherit from ReflectableT<Derived>");
            static_assert(Reflectable<Derived>, "Derived must implement static void Reflect(ReflectTag, MetaClass<Derived>&)");
            RegisterSelf();
        }

        ReflectableT(const ReflectableT&) { RegisterSelf(); }

        ReflectableT(ReflectableT&& other) noexcept {
            other.UnregisterSelf();
            RegisterSelf();
        }

        ReflectableT& operator=(const ReflectableT&) = default;

        ReflectableT& operator=(ReflectableT&& other) noexcept {
            if (this != &other) {
                UnregisterSelf();
                other.UnregisterSelf();
                RegisterSelf();
            }
            return *this;
        }

        ~ReflectableT() noexcept {
            UnregisterSelf();
        }
    };
}