#pragma once

#include <cstdint>
#include <cstddef>
#include <string_view>
#include <vector>

namespace Serialization::Archive {
    class IWriteArchive {
    public:
        virtual ~IWriteArchive() = default;

        virtual void WriteBool(std::string_view key, bool value) = 0;
        virtual void WriteInt64(std::string_view key, int64_t value) = 0;
        virtual void WriteUInt64(std::string_view key, uint64_t value) = 0;
        virtual void WriteDouble(std::string_view key, double value) = 0;
        virtual void WriteString(std::string_view key, std::string_view value) = 0;

        virtual void WriteBytes(std::string_view key, const void* data, size_t size) = 0;

        virtual void BeginObject(std::string_view key) = 0;
        virtual void EndObject() = 0;

        virtual void BeginArray(std::string_view key, size_t count) = 0;
        virtual void EndArray() = 0;

        virtual std::vector<std::byte> SaveToBytes() const = 0;
    };
}