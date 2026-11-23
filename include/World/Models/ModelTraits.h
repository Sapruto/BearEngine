#pragma once

#include <cstdint>
#include <string_view>
#include <type_traits>

namespace World::Models {
    using ModelTypeId = uint64_t;

    namespace Detail {
        constexpr ModelTypeId HashString(std::string_view str) noexcept {
            ModelTypeId hash = 14695981039346656037ULL;
            for (char c : str) {
                hash ^= static_cast<uint8_t>(c);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        template <typename T>
        constexpr std::string_view RawTypeName() noexcept {
#if defined(__clang__) || defined(__GNUC__)
            return __PRETTY_FUNCTION__;
#elif defined(_MSC_VER)
            return __FUNCSIG__;
#else
#error "Unsupported compiler for compile-time TypeId"
#endif
        }
    }

    template <typename T>
    constexpr ModelTypeId GetModelTypeId() noexcept {
        using CleanT = std::remove_cvref_t<T>;
        return Detail::HashString(Detail::RawTypeName<CleanT>());
    }

    class ISceneModel;
    class IObjectModel;

    template <typename T>
    concept IsSceneModel = std::is_base_of_v<ISceneModel, T> && !std::is_same_v<ISceneModel, T>;

    template <typename T>
    concept IsObjectModel = std::is_base_of_v<IObjectModel, T> && !std::is_same_v<IObjectModel, T>;
}