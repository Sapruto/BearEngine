#pragma once

namespace Serialization {
    namespace Meta {
        class MetaStorage;
    }

    namespace Archive {
        class IWriteArchive;
    }
}

namespace World {
    namespace Topology {
        class MonitoredArea;
    }
}

namespace Serialization::Parsing {
    class Serializator {
    private:
        Meta::MetaStorage& metaStorage;

    public:
        Serializator();
        ~Serializator() = default;

        void SerializeArea(const World::Topology::MonitoredArea& area, Archive::IWriteArchive& out);
    };
}