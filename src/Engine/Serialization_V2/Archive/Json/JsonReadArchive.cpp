#include "Engine/Serialization_V2/Archive/Json/JsonReadArchive.h"

#include <fstream>
#include <iterator>
#include <vector>

#include <rapidjson/document.h>

using namespace Serialization::Archive;

struct JsonReadArchive::Impl {
    struct Frame {
        const rapidjson::Value* value;
        rapidjson::SizeType arrayIndex = 0;
        rapidjson::Value::ConstMemberIterator memberIt{};
        bool memberIterStarted = false;
    };

    rapidjson::Document document;
    std::vector<Frame> stack;

    const rapidjson::Value* FindMember(std::string_view key) {
        if (stack.empty()) return nullptr;
        Frame& current = stack.back();

        if (current.value->IsArray()) {
            if (current.arrayIndex < current.value->Size()) {
                return &(*current.value)[current.arrayIndex++];
            }
            return nullptr;
        }

        if (current.value->IsObject()) {
            if (current.memberIterStarted && current.memberIt != current.value->MemberEnd()) {
                std::string_view currentKey(
                    current.memberIt->name.GetString(),
                    current.memberIt->name.GetStringLength()
                );
                if (currentKey == key) {
                    return &current.memberIt->value;
                }
            }

            rapidjson::Value keyRef(
                rapidjson::StringRef(key.data(), static_cast<rapidjson::SizeType>(key.size()))
            );
            auto it = current.value->FindMember(keyRef);
            if (it != current.value->MemberEnd()) {
                return &it->value;
            }
        }
        return nullptr;
    }
};

JsonReadArchive::JsonReadArchive()
    : impl(std::make_unique<Impl>()) {}

JsonReadArchive::~JsonReadArchive() = default;
JsonReadArchive::JsonReadArchive(JsonReadArchive&&) noexcept = default;
JsonReadArchive& JsonReadArchive::operator=(JsonReadArchive&&) noexcept = default;

bool JsonReadArchive::HexToBytes(std::string_view hex, void* outData, size_t expectedSize) {
    if (hex.size() != expectedSize * 2) return false;
    auto* out = static_cast<uint8_t*>(outData);

    auto decodeChar = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        return -1;
    };

    for (size_t i = 0; i < expectedSize; ++i) {
        int hi = decodeChar(hex[i * 2]);
        int lo = decodeChar(hex[i * 2 + 1]);
        if (hi < 0 || lo < 0) return false;
        out[i] = static_cast<uint8_t>((hi << 4) | lo);
    }
    return true;
}

bool JsonReadArchive::Parse(std::string_view json) {
    impl->stack.clear();
    impl->document.Parse(json.data(), json.size());
    if (impl->document.HasParseError() || !impl->document.IsObject()) {
        return false;
    }
    impl->stack.push_back({&impl->document, 0});
    return true;
}

bool JsonReadArchive::LoadFromFile(const std::string& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) return false;
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return Parse(content);
}

bool JsonReadArchive::ReadBool(std::string_view key, bool& outValue) {
    const auto* val = impl->FindMember(key);
    if (!val || !val->IsBool()) return false;
    outValue = val->GetBool();
    return true;
}

bool JsonReadArchive::ReadInt64(std::string_view key, int64_t& outValue) {
    const auto* val = impl->FindMember(key);
    if (!val || !val->IsInt64()) return false;
    outValue = val->GetInt64();
    return true;
}

bool JsonReadArchive::ReadUInt64(std::string_view key, uint64_t& outValue) {
    const auto* val = impl->FindMember(key);
    if (!val || !val->IsUint64()) return false;
    outValue = val->GetUint64();
    return true;
}

bool JsonReadArchive::ReadDouble(std::string_view key, double& outValue) {
    const auto* val = impl->FindMember(key);
    if (!val || !val->IsNumber()) return false;
    outValue = val->GetDouble();
    return true;
}

bool JsonReadArchive::ReadString(std::string_view key, std::string& outValue) {
    const auto* val = impl->FindMember(key);
    if (!val || !val->IsString()) return false;
    outValue.assign(val->GetString(), val->GetStringLength());
    return true;
}

bool JsonReadArchive::ReadBytes(std::string_view key, void* outData, size_t expectedSize) {
    std::string hex;
    if (!ReadString(key, hex)) return false;
    return HexToBytes(hex, outData, expectedSize);
}

bool JsonReadArchive::BeginObject(std::string_view key) {
    const auto* val = impl->FindMember(key);
    if (!val || !val->IsObject()) return false;
    impl->stack.push_back({val, 0});
    return true;
}

bool JsonReadArchive::NextKey(std::string_view& outKey) {
    if (impl->stack.empty()) return false;
    auto& current = impl->stack.back();
    if (!current.value->IsObject()) return false;

    if (!current.memberIterStarted) {
        current.memberIt = current.value->MemberBegin();
        current.memberIterStarted = true;
    }
    else if (current.memberIt != current.value->MemberEnd()) {
        current.memberIt++;
    }

    if (current.memberIt == current.value->MemberEnd()) {
        return false;
    }

    outKey = std::string_view(
        current.memberIt->name.GetString(),
        current.memberIt->name.GetStringLength()
    );
    return true;
}

void JsonReadArchive::EndObject() {
    if (impl->stack.size() > 1) {
        impl->stack.pop_back();
    }
}

bool JsonReadArchive::BeginArray(std::string_view key, size_t& outCount) {
    const auto* val = impl->FindMember(key);
    if (!val || !val->IsArray()) return false;
    outCount = val->Size();
    impl->stack.push_back({val, 0});
    return true;
}

void JsonReadArchive::EndArray() {
    if (impl->stack.size() > 1) {
        impl->stack.pop_back();
    }
}

bool JsonReadArchive::LoadFromBytes(std::span<const std::byte> data) {
    const std::string_view json(
        reinterpret_cast<const char*>(data.data()),
        data.size()
    );
    return Parse(json);
}