#pragma once

#include <concepts>

namespace Serialization::Meta {
    class FieldTag {};
    class DefaultFieldTag final : public FieldTag {};

    template<typename T>
    concept FieldTaggable = std::derived_from<T, FieldTag>;
}