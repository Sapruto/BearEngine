#pragma once

#include "../Base/IReadArchive.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

namespace Serialization::Archive {
    class JsonReadArchive : public IReadArchive {
    private:
        struct Impl;
        std::unique_ptr<Impl> impl;

        static bool HexToBytes(std::string_view hex, void* outData, size_t expectedSize);

    public:
        JsonReadArchive();
        ~JsonReadArchive() override;

        JsonReadArchive(JsonReadArchive&&) noexcept;
        JsonReadArchive& operator=(JsonReadArchive&&) noexcept;

        bool Parse(std::string_view json);
        bool LoadFromFile(const std::string& filePath);

        bool ReadBool(std::string_view key, bool& outValue) override;
        bool ReadInt64(std::string_view key, int64_t& outValue) override;
        bool ReadUInt64(std::string_view key, uint64_t& outValue) override;
        bool ReadDouble(std::string_view key, double& outValue) override;
        bool ReadString(std::string_view key, std::string& outValue) override;
        bool ReadBytes(std::string_view key, void* outData, size_t expectedSize) override;

        bool BeginObject(std::string_view key) override;
        bool NextKey(std::string_view& outKey) override;
        void EndObject() override;

        bool BeginArray(std::string_view key, size_t& outCount) override;
        void EndArray() override;

        bool LoadFromBytes(std::span<const std::byte> data) override;
    };
}