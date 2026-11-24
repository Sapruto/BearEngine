#pragma once

#include "../Models/ModelStorages.h"

namespace World::Objects {
    class Object {
    private:
        Models::ObjectModelStorage modelStorage;

    public:
        Object() = default;

        Models::ObjectModelStorage& GetModelStorage() { return modelStorage; }
    };
}