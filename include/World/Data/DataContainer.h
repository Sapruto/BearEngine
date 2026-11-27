#pragma once

#include "Types.h"
#include "DataTag.h"

#include "../Models/ObjectModel.h"

#include <vector>

namespace World::Data {
    struct DataContainer : public DataTag, public Models::ObjectModelT<DataContainer> {
    private:
        Objects::Object* owner = nullptr;

    public:
        std::vector<DataKey> dataIds;

        void OnAttach(Objects::Object* object) override { owner = object; }
        void OnDetach() override { owner = nullptr; }

        Objects::Object* GetOwner() { return owner; }
    };
}