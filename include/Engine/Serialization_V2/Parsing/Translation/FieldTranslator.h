#pragma once

#include "General/TypeGeneration/TypeId.h"
#include "../../Meta/Fields/IField.h"
#include "../../Meta/Fields/FieldTags.h"
#include "../../Meta/MetaStorage.h"
#include "../../Meta/Reflect/ReflectableConcept.h"
#include "../../Archive/Base/IWriteArchive.h"
#include "../../Archive/Base/IReadArchive.h"

#include <unordered_map>
#include <concepts>
#include <cstdint>
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>
#include <memory>

namespace Serialization::Parsing {
    struct CodecKey {
        General::Typing::TypeId fieldTypeId = 0;
        General::Typing::TypeId tagTypeId = 0;

        bool operator==(const CodecKey&) const noexcept = default;
    };

    struct CodecKeyHash {
        std::size_t operator()(const CodecKey& k) const noexcept {
            return static_cast<std::size_t>(k.fieldTypeId ^ (k.tagTypeId * 0x9e3779b97f4a7c15ULL));
        }
    };

    class FieldTranslator;

    namespace Detail {
        template<typename T>
        concept CustomTranslatable = requires(std::string_view name, T& mutVal, const T& constVal,
                                                Archive::IWriteArchive& out, Archive::IReadArchive& in) {
            { T::WriteCustom(name, constVal, out) } -> std::same_as<void>;
            { T::ReadCustom(name, mutVal, in) } -> std::same_as<void>;
        };

        template<typename T>
        concept ByteBufferType = std::same_as<T, std::vector<std::uint8_t>> || std::same_as<T, std::vector<std::byte>>;

        template<typename T>
        concept StdVectorType = requires(T& v) {
            typename T::value_type;
            { v.size() } -> std::convertible_to<std::size_t>;
            { v.resize(std::size_t{}) };
            { v.begin() };
            { v.end() };
        } && !std::same_as<T, std::string> && !std::same_as<T, std::string_view> && !ByteBufferType<T>;

        template<typename T>
        concept UniquePtrType = requires(T& p) {
            typename T::element_type;
            { p.get() };
            { p.reset() };
        };

        template<typename FieldT>
        void WriteReflectable(const FieldTranslator& translator, std::string_view name, const FieldT& value, Archive::IWriteArchive& out);

        template<typename FieldT>
        void ReadReflectable(const FieldTranslator& translator, std::string_view name, FieldT& value, Archive::IReadArchive& in);

        template<typename FieldT>
        struct DefaultCodecImpl {
            static void Write(std::string_view name, const FieldT& value, const FieldTranslator& translator, Archive::IWriteArchive& out) {
                if constexpr (std::same_as<FieldT, bool>) {
                    out.WriteBool(name, value);
                }
                else if constexpr (std::signed_integral<FieldT>) {
                    out.WriteInt64(name, static_cast<std::int64_t>(value));
                }
                else if constexpr (std::unsigned_integral<FieldT>) {
                    out.WriteUInt64(name, static_cast<std::uint64_t>(value));
                }
                else if constexpr (std::floating_point<FieldT>) {
                    out.WriteDouble(name, static_cast<double>(value));
                }
                else if constexpr (std::same_as<FieldT, std::string> || std::same_as<FieldT, std::string_view>) {
                    out.WriteString(name, value);
                }
                else if constexpr (ByteBufferType<FieldT>) {
                    out.BeginObject(name);
                    out.WriteUInt64("size", value.size());
                    if (!value.empty()) {
                        out.WriteBytes("data", value.data(), value.size());
                    }
                    out.EndObject();
                }
                else if constexpr (requires { FieldT::WriteCustom(name, value, out); }) {
                    FieldT::WriteCustom(name, value, out);
                }
                else if constexpr (Meta::Reflectable<FieldT>) {
                    WriteReflectable(translator, name, value, out);
                }
                else if constexpr (StdVectorType<FieldT>) {
                    using ElemT = typename FieldT::value_type;
                    out.BeginArray(name, value.size());
                    for (const auto& elem : value) {
                        DefaultCodecImpl<ElemT>::Write("", elem, translator, out);
                    }
                    out.EndArray();
                }
                else if constexpr (UniquePtrType<FieldT>) {
                    using ElemT = typename FieldT::element_type;
                    out.BeginObject(name);
                    out.WriteBool("has_value", value != nullptr);
                    if (value) {
                        DefaultCodecImpl<ElemT>::Write("value", *value, translator, out);
                    }
                    out.EndObject();
                }
                else {
                    static_assert(sizeof(FieldT) == 0, "Unsupported type in FieldTranslator::Write");
                }
            }

            static void Read(std::string_view name, FieldT& value, const FieldTranslator& translator, Archive::IReadArchive& in) {
                if constexpr (std::same_as<FieldT, bool>) {
                    bool temp = false;
                    if (in.ReadBool(name, temp)) value = temp;
                }
                else if constexpr (std::signed_integral<FieldT>) {
                    std::int64_t temp = 0;
                    if (in.ReadInt64(name, temp)) value = static_cast<FieldT>(temp);
                }
                else if constexpr (std::unsigned_integral<FieldT>) {
                    std::uint64_t temp = 0;
                    if (in.ReadUInt64(name, temp)) value = static_cast<FieldT>(temp);
                }
                else if constexpr (std::floating_point<FieldT>) {
                    double temp = 0.0;
                    if (in.ReadDouble(name, temp)) value = static_cast<FieldT>(temp);
                }
                else if constexpr (std::same_as<FieldT, std::string>) {
                    in.ReadString(name, value);
                }
                else if constexpr (ByteBufferType<FieldT>) {
                    if (in.BeginObject(name)) {
                        std::uint64_t size = 0;
                        if (in.ReadUInt64("size", size)) {
                            value.resize(static_cast<std::size_t>(size));
                            if (size > 0) {
                                in.ReadBytes("data", value.data(), value.size());
                            }
                        }
                        in.EndObject();
                    }
                }
                else if constexpr (requires { FieldT::ReadCustom(name, value, in); }) {
                    FieldT::ReadCustom(name, value, in);
                }
                else if constexpr (Meta::Reflectable<FieldT>) {
                    ReadReflectable(translator, name, value, in);
                }
                else if constexpr (StdVectorType<FieldT>) {
                    using ElemT = typename FieldT::value_type;
                    std::size_t count = 0;
                    if (in.BeginArray(name, count)) {
                        value.resize(count);
                        for (std::size_t i = 0; i < count; ++i) {
                            DefaultCodecImpl<ElemT>::Read("", value[i], translator, in);
                        }
                        in.EndArray();
                    }
                }
                else if constexpr (UniquePtrType<FieldT>) {
                    using ElemT = typename FieldT::element_type;
                    if (in.BeginObject(name)) {
                        bool hasValue = false;
                        if (in.ReadBool("has_value", hasValue) && hasValue) {
                            if (!value) value = std::make_unique<ElemT>();
                            DefaultCodecImpl<ElemT>::Read("value", *value, translator, in);
                        } else {
                            value.reset();
                        }
                        in.EndObject();
                    }
                }
                else {
                    static_assert(sizeof(FieldT) == 0, "Unsupported type in FieldTranslator::Read");
                }
            }
        };
    }

    struct FieldCodec {
        using WriteFn = void(*)(std::string_view name, const void* fieldPtr, const Meta::FieldTag& tag, const FieldTranslator& translator, Archive::IWriteArchive& out);
        using ReadFn = void(*)(std::string_view name, void* fieldPtr, const Meta::FieldTag& tag, const FieldTranslator& translator, Archive::IReadArchive& in);

        WriteFn write = nullptr;
        ReadFn read = nullptr;
    };

    class FieldTranslator {
    private:
        std::unordered_map<CodecKey, FieldCodec, CodecKeyHash> codecs;

        void RegisterPrimitives() {
            Register<bool>();
            Register<std::int8_t>();
            Register<std::int16_t>();
            Register<std::int32_t>();
            Register<std::int64_t>();
            Register<std::uint8_t>();
            Register<std::uint16_t>();
            Register<std::uint32_t>();
            Register<std::uint64_t>();
            Register<float>();
            Register<double>();
            Register<std::string>();
            Register<std::vector<std::uint8_t>>();
            Register<std::vector<std::byte>>();
        }

    public:
        //TODO add new tags
        FieldTranslator() {
            RegisterPrimitives();
        }

        template<typename FieldT, Meta::FieldTaggable TagT = Meta::DefaultFieldTag>
        void Register() {
            using CleanT = std::remove_cvref_t<FieldT>;

            if constexpr (std::same_as<TagT, Meta::DefaultFieldTag>) {
                if constexpr (Detail::StdVectorType<CleanT>) {
                    using ElemT = typename CleanT::value_type;
                    Register<ElemT>();
                }
                else if constexpr (Detail::UniquePtrType<CleanT>) {
                    using ElemT = typename CleanT::element_type;
                    Register<ElemT>();
                }
            }

            CodecKey key{General::Typing::GetTypeId<CleanT>(), General::Typing::GetTypeId<TagT>()};
            codecs[key] = FieldCodec{
                .write = [](std::string_view name, const void* ptr, [[maybe_unused]] const Meta::FieldTag& rawTag, const FieldTranslator& tr, Archive::IWriteArchive& out) {
                    const auto& val = *static_cast<const CleanT*>(ptr);
                    Detail::DefaultCodecImpl<CleanT>::Write(name, val, tr, out);
                },
                .read = [](std::string_view name, void* ptr, [[maybe_unused]] const Meta::FieldTag& rawTag, const FieldTranslator& tr, Archive::IReadArchive& in) {
                    auto& val = *static_cast<CleanT*>(ptr);
                    Detail::DefaultCodecImpl<CleanT>::Read(name, val, tr, in);
                }
            };
        }

        bool WriteField(const void* instance, const Meta::IField& field, Archive::IWriteArchive& out) const {
            CodecKey exactKey{field.typeId, field.GetTagTypeId()};
            if (auto it = codecs.find(exactKey); it != codecs.end() && it->second.write) {
                it->second.write(field.name, field.GetPtr(instance), field.GetTag(), *this, out);
                return true;
            }

            CodecKey defaultKey{field.typeId, General::Typing::GetTypeId<Meta::DefaultFieldTag>()};
            if (auto it = codecs.find(defaultKey); it != codecs.end() && it->second.write) {
                it->second.write(field.name, field.GetPtr(instance), field.GetTag(), *this, out);
                return true;
            }
            return false;
        }

        bool ReadField(void* instance, const Meta::IField& field, Archive::IReadArchive& in) const {
            CodecKey exactKey{field.typeId, field.GetTagTypeId()};
            if (auto it = codecs.find(exactKey); it != codecs.end() && it->second.read) {
                it->second.read(field.name, field.GetPtr(instance), field.GetTag(), *this, in);
                return true;
            }

            CodecKey defaultKey{field.typeId, General::Typing::GetTypeId<Meta::DefaultFieldTag>()};
            if (auto it = codecs.find(defaultKey); it != codecs.end() && it->second.read) {
                it->second.read(field.name, field.GetPtr(instance), field.GetTag(), *this, in);
                return true;
            }
            return false;
        }
    };

    namespace Detail {
        template<typename FieldT>
        void WriteReflectable(const FieldTranslator& translator, std::string_view name, const FieldT& value, Archive::IWriteArchive& out) {
            const auto* subMeta = Meta::GetMetaStorage().GetDesc<FieldT>();
            out.BeginObject(name);
            if (subMeta) {
                for (const auto& subField : subMeta->GetFields()) {
                    translator.WriteField(&value, *subField, out);
                }
            }
            out.EndObject();
        }

        template<typename FieldT>
        void ReadReflectable(const FieldTranslator& translator, std::string_view name, FieldT& value, Archive::IReadArchive& in) {
            const auto* subMeta = Meta::GetMetaStorage().GetDesc<FieldT>();
            if (in.BeginObject(name)) {
                if (subMeta) {
                    for (const auto& subField : subMeta->GetFields()) {
                        translator.ReadField(&value, *subField, in);
                    }
                }
                in.EndObject();
            }
        }
    }
}