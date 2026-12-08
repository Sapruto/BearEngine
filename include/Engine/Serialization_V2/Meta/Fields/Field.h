#pragma once

#include "IField.h"

namespace Serialization::Meta {
    template<typename ClassT, typename FieldT, FieldTaggable TagT = DefaultFieldTag>
    struct Field final : public IField {
        FieldT ClassT::* ptr;
        TagT tag;

        Field(FieldT ClassT::* p, std::string_view n, TagT t)
            : IField(n, CalcOffset(p), General::Typing::GetTypeId<FieldT>()),
            ptr(p),
            tag(std::move(t)) {}

        static std::uintptr_t CalcOffset(FieldT ClassT::* p) noexcept {
            union DummyUnion {
                char raw[sizeof(ClassT)]{};
                ClassT obj;
                DummyUnion() {}
                ~DummyUnion() {}
            } dummy;

            const auto* member = &(dummy.obj.*p);
            return reinterpret_cast<const char*>(member) - dummy.raw;
        }

        void* GetPtr(void* obj) const override {
            return &(static_cast<ClassT*>(obj)->*ptr);
        }

        const void* GetPtr(const void* obj) const override {
            return &(static_cast<const ClassT*>(obj)->*ptr);
        }

        const FieldTag& GetTag() const noexcept override { return tag; }
        General::Typing::TypeId GetTagTypeId() const noexcept override { return General::Typing::GetTypeId<TagT>(); }
    };
}