#pragma once

#include "ModelTraits.h"

namespace World::Objects {
    class Object;
}

namespace World::Models {
    class IObjectModel : public IModelTypable {
    public:
        virtual ~IObjectModel() = default;
        
        virtual void OnAttach([[maybe_unused]] Objects::Object* owner) {}
        virtual void OnDetach() {}
    };

    template<typename Derived>
    class ObjectModelT : public ModelTypable<IObjectModel, Derived> {};
}