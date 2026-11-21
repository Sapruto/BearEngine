#pragma once

#include <cstdint>

namespace World::Objects::Data {
    using DataId = std::uint64_t;
    using GenOrIndex = std::uint32_t;
    using PoolId = std::uint32_t;

    inline constexpr DataId InvalidDataId = 0;

    namespace Detail {
        inline constexpr unsigned indexBits = 32;
        inline constexpr DataId indexMask = (DataId{1} << indexBits) - 1;
    }

    [[nodiscard]] constexpr DataId MakeDataId(GenOrIndex index, GenOrIndex gen) noexcept {
        static_assert(sizeof(DataId) == 2 * sizeof(GenOrIndex),
                    "DataId must pack exactly index + gen");
        return (static_cast<DataId>(gen) << Detail::indexBits) | index;
    }

    [[nodiscard]] constexpr GenOrIndex GetIndex(DataId dataId) noexcept {
        return static_cast<GenOrIndex>(dataId & Detail::indexMask);
    }

    [[nodiscard]] constexpr GenOrIndex GetGen(DataId dataId) noexcept {
        return static_cast<GenOrIndex>(dataId >> Detail::indexBits);
    }

    struct DataKey {
        DataId dataId{};
        PoolId poolId{};
    };
}