#pragma once

#include "../Core/DomainSystem.h"
#include "World/Data/DataPool.h"

#include "Transform2D.h"

namespace Transform {
    template<typename VectorT>
    class TransformDomain2D : public Domains::IDomainSystem, public World::Data::DataPool<Transform2D> {
        
    };
}