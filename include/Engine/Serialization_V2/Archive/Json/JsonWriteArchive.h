#pragma once

#include "../Base/IWriteArchive.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

namespace Serialization::Archive {
    class JsonWriteArchive : public IWriteArchive {
    private:
        struct Impl;
        std::unique_ptr<Impl> impl;

        static std::string BytesToHex(const void* data, size_t size);

    public:
        JsonWriteArchive();
        ~JsonWriteArchive() override;

        JsonWriteArchive(JsonWriteArchive&&) noexcept;
        JsonWriteArchive& operator=(JsonWriteArchive&&) noexcept;

        void WriteBool(std::string_view key, bool value) override;
        void WriteInt64(std::string_view key, int64_t value) override;
        void WriteUInt64(std::string_view key, uint64_t value) override;
        void WriteDouble(std::string_view key, double value) override;
        void WriteString(std::string_view key, std::string_view value) override;
        void WriteBytes(std::string_view key, const void* data, size_t size) override;

        void BeginObject(std::string_view key) override;
        void EndObject() override;

        void BeginArray(std::string_view key, size_t count) override;
        void EndArray() override;

        std::string ToString(bool pretty = true) const;
        bool SaveToFile(const std::string& filePath, bool pretty = true) const;

        std::vector<std::byte> SaveToBytes() const override;
    };
}