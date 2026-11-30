#pragma once

#include "MetaUtilities.h"
#include "MetaClass.h"
#include "MetaConcepts.h"

#include <unordered_map>
#include <memory>
#include <stdexcept>

namespace Serialization::Meta {
    class MetaStorage {
    private:
        std::unordered_map<TypeId, std::unique_ptr<IMetaClass>> typeToMeta;

        template<typename ClassT>
        MetaClass<ClassT>* FindDesc() {
            constexpr TypeId targetId = GetTypeId<ClassT>();
            auto it = typeToMeta.find(targetId);
            return (it != typeToMeta.end()) ? static_cast<MetaClass<ClassT>*>(it->second.get()) : nullptr;
        }

    public:
        template<typename ClassT>
        MetaClass<ClassT>& NewDesc() {
            constexpr TypeId targetId = GetTypeId<ClassT>();
            auto ptr = std::make_unique<MetaClass<ClassT>>();
            auto& ref = *ptr;
            typeToMeta.insert_or_assign(targetId, std::move(ptr));
            return ref;
        }

        template<typename ClassT>
        MetaClass<ClassT>& PatchDesc() {
            if (auto* existing = FindDesc<ClassT>()) {
                return *existing;
            }
            throw std::runtime_error("Class is not registered yet. Call NewDesc or Register first.");
        }

        template<Reflectable ClassT>
        MetaClass<ClassT>& Register() {
            auto& desc = NewDesc<ClassT>();
            ClassT::Reflect(ReflectTag{}, desc);
            desc.Apply();
            return desc;
        }

        template<typename ClassT>
        const MetaClass<ClassT>* GetDesc() {
            constexpr TypeId targetId = GetTypeId<ClassT>();
            auto it = typeToMeta.find(targetId);
            if (it != typeToMeta.end()) {
                return static_cast<const MetaClass<ClassT>*>(it->second.get());
            }

            if constexpr (Reflectable<ClassT>) {
                return &Register<ClassT>();
            }

            return nullptr;
        }

        const IMetaClass* GetDesc(TypeId targetId) const {
            auto it = typeToMeta.find(targetId);
            return (it != typeToMeta.end()) ? it->second.get() : nullptr;
        }
    };

    inline MetaStorage& GetMetaStorage() {
        static MetaStorage instance;
        return instance;
    }

    /*
    Example in MyClass:
    class MyClass {
    private:
        int field1;
        float field2;

    public:
        static void Reflect(ReflectTag, MetaClass<MyClass>& desc) {
            desc.SetName("MyClass")
                .AddField(&MyClass::field1, "name_type_1")
                .AddField(&MyClass::field2, "name_type_2", CustomTag{});
        }
    };
    */
}