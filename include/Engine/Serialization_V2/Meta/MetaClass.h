#pragma once

#include "MetaFieldTags.h"
#include "MetaField.h"

#include <string_view>
#include <algorithm>
#include <vector>
#include <memory>

namespace Serialization::Meta {
    class IMetaClass {
    public:
        std::string_view className;

        IMetaClass(std::string_view name)
            : className(name) {}
        virtual ~IMetaClass() = default;
    };

    template<typename ClassT>
    class MetaClass final : public IMetaClass {
    private:
        std::vector<std::unique_ptr<IField>> fields;

    public:
        explicit MetaClass(std::string_view name = "NONE")
            : IMetaClass(name) {}

        MetaClass& SetName(std::string_view name) noexcept {
            className = name;
            return *this;
        }

        template<typename FieldT, FieldTaggable TagT = DefaultFieldTag>
        MetaClass& AddField(FieldT ClassT::* field, std::string_view name, TagT tag = TagT{}) {
            fields.push_back(std::make_unique<Field<ClassT, FieldT, TagT>>(
                field, name, std::move(tag)
            ));
            return *this;
        }

        template<typename FieldT>
        MetaClass& RemoveField(FieldT ClassT::* field) {
            auto targetOffset = Field<ClassT, FieldT>::CalcOffset(field);
            std::erase_if(fields, [targetOffset](const auto& f) {
                return f->offset == targetOffset;
            });
            return *this;
        }

        template<typename FieldT, FieldTaggable TagT = DefaultFieldTag>
        MetaClass& UpsertField(FieldT ClassT::* field, std::string_view name, TagT tag = TagT{}) {
            auto targetOffset = Field<ClassT, FieldT>::CalcOffset(field);
            auto newField = std::make_unique<Field<ClassT, FieldT, TagT>>(
                field, name, std::move(tag)
            );

            auto it = std::ranges::find_if(fields, [targetOffset](const auto& f) {
                return f->offset == targetOffset;
            });

            if (it != fields.end()) {
                *it = std::move(newField);
            }
            else {
                fields.push_back(std::move(newField));
            }
            return *this;
        }

        const std::vector<std::unique_ptr<IField>>& GetFields() const noexcept {
            return fields;
        }

        template<typename ValueT>
        bool SetField(ClassT& instance, std::string_view fieldName, ValueT&& value) const {
            using RawT = std::remove_cvref_t<ValueT>;

            auto it = std::ranges::find_if(fields, [fieldName](const auto& f) {
                return f->name == fieldName;
            });

            if (it == fields.end() || (*it)->typeId != GetTypeId<RawT>()) {
                return false;
            }

            *static_cast<RawT*>((*it)->GetPtr(&instance)) = std::forward<ValueT>(value);
            return true;
        }
    };
}