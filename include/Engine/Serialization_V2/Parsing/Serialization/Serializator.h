#pragma once

#include "../FieldTranslation/FieldTranslator.h"

namespace Serialization {
    namespace Meta {
        class IMetaClass;
        class MetaStorage;
    }

    namespace Archive {
        class IWriteArchive;
    }
}

namespace World {
    namespace Topology {
        class TopologyNode;
        class MonitoredArea;
    }
}

namespace Serialization::Parsing {
    class Serializator {
    private:
        Meta::MetaStorage& metaStorage;
        FieldTranslator translator;

        void SerializeFields(void* instance, const Meta::IMetaClass& meta, Archive::IWriteArchive& out);

    public:
        Serializator();
        ~Serializator() = default;

        void SerializeArea(const World::Topology::MonitoredArea& area, Archive::IWriteArchive& out);
    };
}