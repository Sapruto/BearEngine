#pragma once

#include "World/Objects/Object.h"

namespace Domains {
    class IDomainSystem {
    public:
        virtual ~IDomainSystem() = default;
        
        virtual void StartDomain() {}
        virtual void BeginFrameDomain() {}
        virtual void EndFrameDomain() {}
        virtual void DestroyDomain() {}

        virtual void AddByObject(World::Objects::Object* gameObject) = 0;
        virtual void RemoveByObject(World::Objects::Object* gameObject) = 0;
    };
}