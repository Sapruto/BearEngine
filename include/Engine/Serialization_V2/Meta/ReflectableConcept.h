#pragma once

#include "MetaClass.h"

#include <concepts>

namespace Serialization::Meta {
    struct ReflectTag final { explicit ReflectTag() = default; };

    template<typename T>
    concept Reflectable = requires(ReflectTag tag, MetaClass<T>& desc) {
        { T::Reflect(tag, desc) } -> std::same_as<void>;
    };
}