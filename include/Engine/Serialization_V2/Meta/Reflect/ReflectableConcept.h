#pragma once

#include <concepts>

namespace Serialization::Meta {
    template<typename ClassT>
    class MetaClass;

    struct ReflectTag final { explicit ReflectTag() = default; };

    template<typename T>
    concept Reflectable = requires(ReflectTag tag, MetaClass<T>& desc) {
        { T::Reflect(tag, desc) } -> std::same_as<void>;
    };
}