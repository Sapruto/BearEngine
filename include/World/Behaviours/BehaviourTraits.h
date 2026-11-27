#pragma once

#include <array>
#include <concepts>
#include <cstdint>
#include <span>
#include <string_view>
#include <type_traits>

namespace World::Behaviours {
    using BehaviourTypeId = uint64_t;

    struct BehaviourId {
        BehaviourTypeId id = 0;
        std::span<const BehaviourTypeId> parents{};

        constexpr bool IsA(BehaviourTypeId targetId) const noexcept {
            if (id == targetId) {
                return true;
            }
            for (BehaviourTypeId parent : parents) {
                if (parent == targetId) {
                    return true;
                }
            }
            return false;
        }

        template<typename T>
        constexpr bool IsA() const noexcept;

        constexpr bool operator==(const BehaviourId& other) const noexcept {
            return id == other.id;
        }
    };

    namespace Detail {
        constexpr BehaviourTypeId HashString(std::string_view str) noexcept {
            BehaviourTypeId hash = 14695981039346656037ULL;
            for (char c : str) {
                hash ^= static_cast<uint8_t>(c);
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

        template<typename T>
        constexpr BehaviourTypeId TypeHash() noexcept {
            return HashString(RawTypeName<std::remove_cvref_t<T>>());
        }

        template<typename T>
        concept HasStaticBehaviourId = requires {
            { T::StaticBehaviourId() } -> std::same_as<BehaviourId>;
        };

        template<typename... Parents>
        constexpr size_t CountAncestors() noexcept {
            if constexpr (sizeof...(Parents) == 0) {
                return 0;
            }
            else {
                auto countOne = []<typename P>() -> size_t {
                    if constexpr (HasStaticBehaviourId<P>) {
                        return P::StaticBehaviourId().parents.size() + 1;
                    } else {
                        return 1;
                    }
                };
                return (0 + ... + countOne.template operator()<Parents>());
            }
        }

        template<typename... Parents>
        constexpr auto BuildParentsArray() noexcept {
            constexpr size_t total = CountAncestors<Parents...>();
            std::array<BehaviourTypeId, total> result{};
            size_t index = 0;

            if constexpr (sizeof...(Parents) > 0) {
                auto appendParent = [&]<typename P>() {
                    if constexpr (HasStaticBehaviourId<P>) {
                        constexpr auto pId = P::StaticBehaviourId();
                        for (BehaviourTypeId ancestor : pId.parents) {
                            result[index++] = ancestor;
                        }
                        result[index++] = pId.id;
                    }
                    else {
                        result[index++] = TypeHash<P>();
                    }
                };
                (appendParent.template operator()<Parents>(), ...);
            }

            return result;
        }

        template<typename Derived, typename... Parents>
        struct BehaviourStorage {
            static constexpr auto s_parents = BuildParentsArray<Parents...>();
            static constexpr BehaviourTypeId s_id = TypeHash<Derived>();

            static constexpr BehaviourId Get() noexcept {
                return BehaviourId{ s_id, s_parents };
            }
        };
    }

    template<typename T>
    constexpr BehaviourId BehaviourType() noexcept {
        using CleanT = std::remove_cvref_t<T>;
        if constexpr (Detail::HasStaticBehaviourId<CleanT>) {
            return CleanT::StaticBehaviourId();
        }
        else {
            return BehaviourId{ Detail::TypeHash<CleanT>(), {} };
        }
    }

    template<typename T>
    constexpr bool BehaviourId::IsA() const noexcept {
        return IsA(BehaviourType<T>().id);
    }
}