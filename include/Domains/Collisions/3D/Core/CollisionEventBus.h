#pragma once

#include "ShapeRegistry.h"
#include "ContactData.h"
#include "World/Data/Types.h"

#include <functional>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <utility>
#include <algorithm>

namespace Collisions {
    class CollisionEventBus {
    public:
        enum class CollisionEventType { ENTER, STAY, EXIT };
        enum class FilterMode { AnyOf, AllOf };

        using Callback = std::function<void(World::Data::DataKey, World::Data::DataKey, const ContactData*, ShapeRegistry&)>;

    private:
        using DataKey = World::Data::DataKey;
        using Pair = std::pair<DataKey, DataKey>;

        struct DataKeyHash {
            size_t operator()(const DataKey& k) const noexcept {
                size_t h1 = std::hash<World::Data::DataId>{}(k.dataId);
                size_t h2 = std::hash<World::Data::PoolId>{}(k.poolId);
                return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
            }
        };

        struct PairHash {
            size_t operator()(const Pair& p) const noexcept {
                size_t h1 = DataKeyHash{}(p.first);
                size_t h2 = DataKeyHash{}(p.second);
                return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
            }
        };

        struct Subscriber {
            CollisionEventType eventType;
            Callback callback;
            std::unordered_set<DataKey, DataKeyHash> filter;
            FilterMode filterMode = FilterMode::AnyOf;
        };

        ShapeRegistry& registry;

        std::unordered_map<size_t, Subscriber> subscribers;
        std::unordered_map<CollisionEventType, std::vector<size_t>> universalIdsByType;
        std::unordered_map<DataKey, std::vector<size_t>, DataKeyHash> byShapeKey;

        std::unordered_map<Pair, ContactData, PairHash> currentFrame;
        std::unordered_set<Pair, PairHash> previousFrame;
        mutable std::unordered_set<size_t> seenBuffer;

        size_t nextSubscriberId = 1;

        static Pair MakeKey(DataKey a, DataKey b) {
            return a < b ? Pair{ a, b } : Pair{ b, a };
        }

        bool MatchesFilter(const Subscriber& sub, DataKey a, DataKey b) const {
            if (sub.filter.empty()) return true;
            const bool hasA = sub.filter.count(a) > 0;
            const bool hasB = sub.filter.count(b) > 0;
            return sub.filterMode == FilterMode::AllOf ? (hasA && hasB) : (hasA || hasB);
        }

        void DispatchEvent(CollisionEventType type, DataKey a, DataKey b, const ContactData* contact) {
            seenBuffer.clear();
            const bool isExit = (type == CollisionEventType::EXIT);

            auto tryDispatch = [&](size_t subId) {
                if (!seenBuffer.insert(subId).second) return;
                auto it = subscribers.find(subId);
                if (it == subscribers.end()) return;

                const auto& sub = it->second;
                if (sub.eventType != type) return;
                if (!MatchesFilter(sub, a, b)) return;
                if (!isExit && (!registry.IsAlive(a) || !registry.IsAlive(b))) return;

                sub.callback(a, b, contact, registry);
            };

            if (auto uIt = universalIdsByType.find(type); uIt != universalIdsByType.end()) {
                for (size_t id : uIt->second) tryDispatch(id);
            }

            if (auto it = byShapeKey.find(a); it != byShapeKey.end()) {
                for (size_t id : it->second) tryDispatch(id);
            }

            if (a != b) {
                if (auto it = byShapeKey.find(b); it != byShapeKey.end()) {
                    for (size_t id : it->second) tryDispatch(id);
                }
            }
        }

    public:
        explicit CollisionEventBus(ShapeRegistry& reg) : registry(reg) {}

        size_t Subscribe(Callback cb,
                        CollisionEventType type = CollisionEventType::ENTER,
                        std::unordered_set<DataKey, DataKeyHash> filter = {},
                        FilterMode mode = FilterMode::AnyOf) {
            const size_t id = nextSubscriberId++;
            Subscriber sub{ type, std::move(cb), std::move(filter), mode };

            if (sub.filter.empty()) {
                universalIdsByType[type].push_back(id);
            }
            else {
                for (const DataKey& key : sub.filter) {
                    byShapeKey[key].push_back(id);
                }
            }

            subscribers.emplace(id, std::move(sub));
            return id;
        }

        void Unsubscribe(size_t id) {
            auto it = subscribers.find(id);
            if (it == subscribers.end()) return;

            const auto& sub = it->second;
            auto removeFrom = [&](auto& vec) {
                vec.erase(std::remove(vec.begin(), vec.end(), id), vec.end());
            };

            if (sub.filter.empty()) {
                removeFrom(universalIdsByType[sub.eventType]);
            }
            else {
                for (const DataKey& key : sub.filter) {
                    if (auto it2 = byShapeKey.find(key); it2 != byShapeKey.end()) {
                        removeFrom(it2->second);
                    }
                }
            }
            subscribers.erase(it);
        }

        void Report(const ContactData& contact) {
            if (contact.a == contact.b) return;
            currentFrame[MakeKey(contact.a, contact.b)] = contact;
        }

        void Flush() {
            for (const auto& [pair, contact] : currentFrame) {
                const bool existed = previousFrame.count(pair) > 0;
                DispatchEvent(existed ? CollisionEventType::STAY : CollisionEventType::ENTER,
                                pair.first, pair.second, &contact);
            }

            for (const auto& pair : previousFrame) {
                if (currentFrame.count(pair) == 0) {
                    DispatchEvent(CollisionEventType::EXIT, pair.first, pair.second, nullptr);
                }
            }

            previousFrame.clear();
            for (const auto& [pair, contact] : currentFrame) {
                if (registry.IsAlive(pair.first) && registry.IsAlive(pair.second)) {
                    previousFrame.insert(pair);
                }
            }
            currentFrame.clear();
        }
    };
}