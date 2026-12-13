#pragma once

#include <vector>

namespace Serialization::Parsing {
    class IClassCreator {
    public:
        virtual ~IClassCreator() = default;

        virtual void* Create() = 0;
        virtual void Destroy(void* instance) = 0;

        virtual void Attach(void* instance, const std::vector<void*>& parents) = 0;
        virtual void Detach(void* instance, const std::vector<void*>& parents) = 0;
    };
}