#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <span>

namespace Serialization::Archive {
    class IReadArchive {
    public:
        virtual ~IReadArchive() = default;

        virtual bool ReadBool(std::string_view key, bool& outValue) = 0;
        virtual bool ReadInt64(std::string_view key, int64_t& outValue) = 0;
        virtual bool ReadUInt64(std::string_view key, uint64_t& outValue) = 0;
        virtual bool ReadDouble(std::string_view key, double& outValue) = 0;
        virtual bool ReadString(std::string_view key, std::string& outValue) = 0;

        virtual bool ReadBytes(std::string_view key, void* outData, size_t expectedSize) = 0;

        virtual bool BeginObject(std::string_view key) = 0;
        virtual bool NextKey(std::string_view& outKey) = 0;
        virtual void EndObject() = 0;

        virtual bool BeginArray(std::string_view key, size_t& outCount) = 0;
        virtual void EndArray() = 0;

        virtual bool LoadFromBytes(std::span<const std::byte> data) = 0;
    };
}