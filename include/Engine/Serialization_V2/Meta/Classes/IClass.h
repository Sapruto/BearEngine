#pragma once

#include "../Fields/IField.h"

#include <string_view>
#include <vector>
#include <memory>

namespace Serialization::Meta {
    class IMetaClass {
    protected:
        std::string_view className;

    public:
        IMetaClass(std::string_view name)
            : className(name) {}
        virtual ~IMetaClass() = default;

        std::string_view GetClassName() const { return className; }

        virtual const std::vector<std::unique_ptr<IField>>& GetFields() const = 0;
    };
}