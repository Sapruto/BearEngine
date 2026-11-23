#pragma once

#include "ModelTraits.h"

namespace World::Objects {
    class Object;
}

namespace World::Models {
    class IObjectModel {
    public:
        virtual ~IObjectModel() = default;
        
        virtual void OnAttach(Objects::Object* owner) = 0;
        virtual void OnDetach(Objects::Object* owner) = 0;

        virtual ModelTypeId GetTypeId() const noexcept = 0;
    };

    template<typename Derived>
    class ObjectModelT : public IObjectModel {
    public:
        static constexpr ModelTypeId StaticTypeId() noexcept {
            return GetModelTypeId<Derived>();
        }

        ModelTypeId GetTypeId() const noexcept override {
            return StaticTypeId();
        }
    };
}