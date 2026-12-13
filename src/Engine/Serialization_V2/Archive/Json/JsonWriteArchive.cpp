#include "Engine/Serialization_V2/Archive/Json/JsonWriteArchive.h"

#include <fstream>
#include <utility>
#include <vector>

#include <rapidjson/document.h>
#include <rapidjson/prettywriter.h>
#include <rapidjson/stringbuffer.h>

using namespace Serialization::Archive;

struct JsonWriteArchive::Impl {
    rapidjson::Document document;
    std::vector<rapidjson::Value*> stack;
    std::vector<std::string> pendingKeys;

    Impl() {
        document.SetObject();
        stack.push_back(&document);
    }

    ~Impl() {
        while (stack.size() > 1) {
            delete stack.back();
            stack.pop_back();
        }
    }

    void AddValue(std::string_view key, rapidjson::Value&& val) {
        if (stack.empty()) return;
        auto& allocator = document.GetAllocator();
        rapidjson::Value* current = stack.back();

        if (current->IsArray()) {
            current->PushBack(val, allocator);
        } else if (current->IsObject()) {
            rapidjson::Value keyVal;
            keyVal.SetString(key.data(), static_cast<rapidjson::SizeType>(key.size()), allocator);
            current->AddMember(keyVal, val, allocator);
        }
    }
};

JsonWriteArchive::JsonWriteArchive()
    : impl(std::make_unique<Impl>()) {}

JsonWriteArchive::~JsonWriteArchive() = default;
JsonWriteArchive::JsonWriteArchive(JsonWriteArchive&&) noexcept = default;
JsonWriteArchive& JsonWriteArchive::operator=(JsonWriteArchive&&) noexcept = default;

std::string JsonWriteArchive::BytesToHex(const void* data, size_t size) {
    static constexpr char hexChars[] = "0123456789ABCDEF";
    const auto* bytes = static_cast<const uint8_t*>(data);
    std::string result;
    result.reserve(size * 2);
    for (size_t i = 0; i < size; ++i) {
        result.push_back(hexChars[(bytes[i] >> 4) & 0x0F]);
        result.push_back(hexChars[bytes[i] & 0x0F]);
    }
    return result;
}

void JsonWriteArchive::WriteBool(std::string_view key, bool value) {
    impl->AddValue(key, rapidjson::Value(value));
}

void JsonWriteArchive::WriteInt64(std::string_view key, int64_t value) {
    impl->AddValue(key, rapidjson::Value(value));
}

void JsonWriteArchive::WriteUInt64(std::string_view key, uint64_t value) {
    impl->AddValue(key, rapidjson::Value(value));
}

void JsonWriteArchive::WriteDouble(std::string_view key, double value) {
    impl->AddValue(key, rapidjson::Value(value));
}

void JsonWriteArchive::WriteString(std::string_view key, std::string_view value) {
    rapidjson::Value strVal;
    strVal.SetString(value.data(), static_cast<rapidjson::SizeType>(value.size()), impl->document.GetAllocator());
    impl->AddValue(key, std::move(strVal));
}

void JsonWriteArchive::WriteBytes(std::string_view key, const void* data, size_t size) {
    std::string hex = BytesToHex(data, size);
    WriteString(key, hex);
}

void JsonWriteArchive::BeginObject(std::string_view key) {
    auto* obj = new rapidjson::Value(rapidjson::kObjectType);
    impl->stack.push_back(obj);
    impl->pendingKeys.emplace_back(key);
}

void JsonWriteArchive::EndObject() {
    if (impl->stack.size() <= 1) return;

    rapidjson::Value* finishedObj = impl->stack.back();
    impl->stack.pop_back();

    std::string key = std::move(impl->pendingKeys.back());
    impl->pendingKeys.pop_back();

    impl->AddValue(key, std::move(*finishedObj));
    delete finishedObj;
}

void JsonWriteArchive::BeginArray(std::string_view key, size_t count) {
    auto* arr = new rapidjson::Value(rapidjson::kArrayType);
    arr->Reserve(static_cast<rapidjson::SizeType>(count), impl->document.GetAllocator());
    impl->stack.push_back(arr);
    impl->pendingKeys.emplace_back(key);
}

void JsonWriteArchive::EndArray() {
    if (impl->stack.size() <= 1) return;

    rapidjson::Value* finishedArr = impl->stack.back();
    impl->stack.pop_back();

    std::string key = std::move(impl->pendingKeys.back());
    impl->pendingKeys.pop_back();

    impl->AddValue(key, std::move(*finishedArr));
    delete finishedArr;
}

std::string JsonWriteArchive::ToString(bool pretty) const {
    rapidjson::StringBuffer buffer;
    if (pretty) {
        rapidjson::PrettyWriter<rapidjson::StringBuffer> writer(buffer);
        impl->document.Accept(writer);
    }
    else {
        rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
        impl->document.Accept(writer);
    }
    return buffer.GetString();
}

bool JsonWriteArchive::SaveToFile(const std::string& filePath, bool pretty) const {
    std::ofstream file(filePath, std::ios::binary);
    if (!file.is_open()) return false;
    std::string json = ToString(pretty);
    file.write(json.data(), static_cast<std::streamsize>(json.size()));
    return file.good();
}

std::vector<std::byte> JsonWriteArchive::SaveToBytes() const {
    const std::string json = ToString(true);
    const auto* begin = reinterpret_cast<const std::byte*>(json.data());
    return std::vector<std::byte>(begin, begin + json.size());
}