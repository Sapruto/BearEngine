#pragma once

#include "General/TypeGeneration/TypeId.h"
#include "FieldTags.h"

#include <cstdint>
#include <string_view>

namespace Serialization::Meta {
    struct IField {
        std::string_view name;
        std::uintptr_t offset = 0;
        General::Typing::TypeId typeId;

        IField(std::string_view n, std::uintptr_t off, General::Typing::TypeId id)
            : name(n), offset(off), typeId(id) {}
        virtual ~IField() = default;

        virtual void* GetPtr(void* obj) const = 0;
        virtual const void* GetPtr(const void* obj) const = 0;

        virtual const FieldTag& GetTag() const noexcept = 0;
        virtual General::Typing::TypeId GetTagTypeId() const noexcept = 0;
    };
}