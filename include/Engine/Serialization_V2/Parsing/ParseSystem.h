#pragma once

#include "Engine/Serialization_V2/Archive/Factories/ArchiveFactory.h"
#include "Serialization/Serializator.h"
#include "Deserialization/Deserializator.h"

#include <filesystem>

namespace Serialization::Parsing {
    //TODO1 реализовать архив фабрику чтобы там хранились скажем std::unique_ptr<IReadArhive> и std::unique_ptr<IWriteArchive> получается и мы их давали на выход. А парсинговая система в себе хранила фабрику и давала к ней доступ чтобы можно было сетнуть любой архив возможный, далее нужно в фабрике архивов реализовать создание архивов своих и чтобы у нас они использовались уже в де/сериадизаторе и потом уже парсинговой системой сохранялась в файлики переданные по пути.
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