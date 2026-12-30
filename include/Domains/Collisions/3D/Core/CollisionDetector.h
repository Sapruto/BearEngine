#pragma once

#include "ContactData.h"
#include "Logger/Logger.h"
#include "ShapeRegistry.h"
#include "World/Data/Types.h"

#include <optional>
#include <unordered_map>
#include <functional>

namespace Collisions {
    class CollisionDetector {
    public:
        using NarrowphaseFn = std::optional<ContactData>(*)(
            World::Data::DataKey keyA,
            World::Data::DataKey keyB
        );

    private:
        struct PoolPairKey {
            World::Data::PoolId first;
            World::Data::PoolId second;

            constexpr PoolPairKey(World::Data::PoolId a, World::Data::PoolId b) noexcept
                : first(a < b ? a : b), second(a < b ? b : a) {}

            bool operator==(const PoolPairKey&) const = default;
        };

        struct PoolPairKeyHasher {
            std::size_t operator()(const PoolPairKey& k) const noexcept {
                std::size_t h1 = std::hash<World::Data::PoolId>{}(k.first);
                std::size_t h2 = std::hash<World::Data::PoolId>{}(k.second);
                return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
            }
        };

        std::unordered_map<PoolPairKey, NarrowphaseFn, PoolPairKeyHasher> handlers;

    public:
        template<typename PoolA, typename PoolB, auto CollideFn>
            requires (std::is_base_of_v<IShapePool, PoolA> && std::is_base_of_v<IShapePool, PoolB>)
        void RegisterCollision(const PoolA& poolA, const PoolB& poolB) {
            const World::Data::PoolId idA = poolA.GetShapePoolId();
            const World::Data::PoolId idB = poolB.GetShapePoolId();

            if (idA <= idB) {
                handlers[PoolPairKey(idA, idB)] = [](World::Data::DataKey key1, World::Data::DataKey key2) {
                    return CollideFn(key1, key2);
                };
            }
            else {
                handlers[PoolPairKey(idA, idB)] = [](World::Data::DataKey key1, World::Data::DataKey key2) {
                    return CollideFn(key2, key1);
                };
            }
        }

        std::optional<ContactData> Detect(World::Data::DataKey a, World::Data::DataKey b) const {
            PoolPairKey key(a.poolId, b.poolId);
            auto it = handlers.find(key);
            if (it == handlers.end()) {
                Logging::LoggerFacade::Warn("Pair not registered for collision");
                return std::nullopt;
            }

            const bool swapped = a.poolId > b.poolId;
            auto result = swapped ? it->second(b, a) : it->second(a, b);

            if (result) {
                result->a = a;
                result->b = b;
                if (swapped) {
                    result->normal = -result->normal;
                }
            }
            return result;
        }
    };
}