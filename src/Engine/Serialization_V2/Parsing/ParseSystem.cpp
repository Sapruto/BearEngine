#include "Engine/Serialization_V2/Parsing/ParseSystem.h"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

using namespace Serialization::Parsing;

void ParseSystem::WriteCurrentState(
    const World::Topology::MonitoredArea& area,
    std::filesystem::path path
) {
    if (path.empty()) {
        throw std::invalid_argument("ParseSystem::WriteCurrentState: path is empty");
    }

    if (path.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
        if (ec) {
            throw std::filesystem::filesystem_error(
                "Failed to create parent directories",
                path.parent_path(),
                ec
            );
        }
    }

    std::unique_ptr<Archive::IWriteArchive> writeArchive = factory.CreateWriteArchive();
    if (!writeArchive) {
        throw std::runtime_error("ParseSystem::WriteCurrentState: write archive is not configured");
    }

    serializator.SerializeArea(area, *writeArchive);
    const std::vector<std::byte> bytes = writeArchive->SaveToBytes();

    std::filesystem::path tempPath = path;
    tempPath += ".tmp";

    {
        std::ofstream outFile(tempPath, std::ios::binary | std::ios::trunc);
        if (!outFile.is_open()) {
            throw std::runtime_error("Failed to open temp file for writing: " + tempPath.string());
        }

        if (!bytes.empty()) {
            outFile.write(
                reinterpret_cast<const char*>(bytes.data()),
                static_cast<std::streamsize>(bytes.size())
            );
        }
        outFile.flush();

        if (!outFile) {
            throw std::runtime_error("Failed to write serialized data to: " + tempPath.string());
        }
    }

    std::error_code ec;
    std::filesystem::rename(tempPath, path, ec);
    if (ec) {
        std::error_code removeEc;
        std::filesystem::remove(tempPath, removeEc);
        throw std::filesystem::filesystem_error("Failed to replace target file", tempPath, path, ec);
    }
}

void ParseSystem::ReadFrom(
    World::Topology::MonitoredArea& targetArea,
    std::filesystem::path path
) {
    std::error_code ec;
    if (!std::filesystem::exists(path, ec) || !std::filesystem::is_regular_file(path, ec)) {
        throw std::runtime_error("ParseSystem::ReadFrom: file does not exist: " + path.string());
    }

    const auto fileSize = std::filesystem::file_size(path, ec);
    if (ec) {
        throw std::filesystem::filesystem_error("Failed to get file size", path, ec);
    }

    std::vector<std::byte> bytes(static_cast<size_t>(fileSize));
    std::ifstream inFile(path, std::ios::binary);
    if (!inFile.is_open()) {
        throw std::runtime_error("ParseSystem::ReadFrom: failed to open file: " + path.string());
    }

    if (!bytes.empty()) {
        inFile.read(
            reinterpret_cast<char*>(bytes.data()),
            static_cast<std::streamsize>(bytes.size())
        );
        if (!inFile) {
            throw std::runtime_error("ParseSystem::ReadFrom: failed while reading file: " + path.string());
        }
    }

    std::unique_ptr<Archive::IReadArchive> readArchive = factory.CreateReadArchive();
    if (!readArchive) {
        throw std::runtime_error("ParseSystem::ReadFrom: read archive is not configured");
    }

    if (!readArchive->LoadFromBytes(bytes)) {
        throw std::runtime_error("ParseSystem::ReadFrom: failed to parse archive: " + path.string());
    }

    deserializator.DeserializeArea(targetArea, *readArchive);
}