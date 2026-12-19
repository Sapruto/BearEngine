#pragma once

#include "Engine/Serialization_V2/Archive/Factories/ArchiveFactory.h"
#include "Serialization/Serializator.h"
#include "Deserialization/Deserializator.h"

#include <filesystem>

namespace Serialization::Parsing {
    //TODO2 доделать все биндинги
    class ParseSystem {
    private:
        Serializator serializator;
        Deserializator deserializator;

        Archive::ArchiveFactory& factory;
        
    public:
        ParseSystem(Archive::ArchiveFactory& factory_) : factory(factory_) {}
        ~ParseSystem() = default;

        void WriteCurrentState(const World::Topology::MonitoredArea& area, std::filesystem::path path);
        void ReadFrom(World::Topology::MonitoredArea& targetArea, std::filesystem::path path);
    };
}