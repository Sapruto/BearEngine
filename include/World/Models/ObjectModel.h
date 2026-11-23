#pragma once

#include "ModelTraits.h"

namespace World::Objects {
    class Object;
}

namespace World::Models {
    class IObjectModel : public IModelTypable {
    public:
        virtual ~IObjectModel() = default;
        
        virtual void OnAttach(Objects::Object* owner) = 0;
        virtual void OnDetach(Objects::Object* owner) = 0;
    };

    template<typename Derived>
    class ObjectModelT : public ModelTypable<IObjectModel, Derived> {};
}