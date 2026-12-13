#pragma once

#include "../../Meta/MetaStorage.h"
#include "../../Archive/Base/IReadArchive.h"
#include "World/Topology/MonitoredArea.h"

namespace Serialization::Parsing {
    class Deserializator {
    private:
        Meta::MetaStorage& metaStorage;

        void DeserializeFields(void* instance, const Meta::IMetaClass& meta, Archive::IReadArchive& in);

    public:
        Deserializator() : metaStorage(Meta::GetMetaStorage()) {}
        ~Deserializator() = default;

        void DeserializeArea(World::Topology::MonitoredArea& targetArea, Archive::IReadArchive& in);
    };
}