#pragma once

#include <cstdint>
#include <string_view>
#include <type_traits>

namespace General::Typing {
    using TypeId = std::uint64_t;

    namespace Detail {
        constexpr TypeId HashString(std::string_view str) noexcept {
            TypeId hash = 14695981039346656037ULL;
            for (char c : str) {
                hash ^= static_cast<std::uint8_t>(c);
                hash *= 1099511628211ULL;
            }
            return hash;
        }

        template<typename T>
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

    template<typename T>
    constexpr TypeId GetTypeId() noexcept {
        using CleanT = std::remove_cvref_t<T>;
        return Detail::HashString(Detail::RawTypeName<CleanT>());
    }
}