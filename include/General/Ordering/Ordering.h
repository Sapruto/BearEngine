#pragma once

#include <vector>
#include <algorithm>
#include <iterator>
#include <stdexcept>
#include <cstddef>

namespace General::Ordering {
    enum class MissingPolicy {
        AppendAtEnd,
        Reject,
        Ignore
    };

    template<typename IdentifierT>
    struct OrderingConfig {
        std::vector<IdentifierT> order;
        MissingPolicy missingPolicy = MissingPolicy::AppendAtEnd;

        static OrderingConfig FromList(std::vector<IdentifierT> list,
                                    MissingPolicy policy = MissingPolicy::AppendAtEnd) {
            return OrderingConfig{std::move(list), policy};
        }
    };

    template<typename IdentifierT>
    class Ordering {
    private:
        OrderingConfig<IdentifierT> config;

    public:
        Ordering() = default;
        explicit Ordering(OrderingConfig<IdentifierT> config_)
            : config(std::move(config_)) {}

        void SetConfig(OrderingConfig<IdentifierT> config_) {
            config = std::move(config_);
        }
        const OrderingConfig<IdentifierT>& GetConfig() const { return config; }

        void AddOrder(IdentifierT id) { config.order.push_back(std::move(id)); }
        bool RemoveOrder(const IdentifierT& id) {
            auto it = std::find(config.order.begin(), config.order.end(), id);
            if (it == config.order.end()) return false;
            config.order.erase(it);
            return true;
        }

        template<typename Container>
        void BuildPermutation(const Container& orderables, std::vector<std::size_t>& outPermutation) const {
            outPermutation.clear();
            const std::size_t n = orderables.size();
            if (n == 0) return;

            const std::size_t orderSize = config.order.size();
            const std::size_t unknownRank = orderSize;
            const std::size_t bucketCount = orderSize + 1;

            constexpr std::size_t StackLimit = 64;
            constexpr std::size_t IgnoreRank = static_cast<std::size_t>(-1);

            std::size_t stackRanks[StackLimit];
            std::vector<std::size_t> heapRanks;
            std::size_t* ranks = stackRanks;
            if (n > StackLimit) {
                heapRanks.resize(n);
                ranks = heapRanks.data();
            }

            std::size_t stackCounts[StackLimit + 1];
            std::vector<std::size_t> heapCounts;
            std::size_t* counts = stackCounts;
            if (bucketCount > StackLimit + 1) {
                heapCounts.resize(bucketCount, 0);
                counts = heapCounts.data();
            }
            else {
                std::fill_n(counts, bucketCount, 0);
            }

            std::size_t validCount = 0;
            for (std::size_t i = 0; i < n; i++) {
                const auto& id = orderables[i]->GetIdentifier();
                auto it = std::find(config.order.begin(), config.order.end(), id);
                if (it != config.order.end()) {
                    const std::size_t r = static_cast<std::size_t>(std::distance(config.order.begin(), it));
                    ranks[i] = r;
                    ++counts[r];
                    ++validCount;
                }
                else {
                    switch (config.missingPolicy) {
                        case MissingPolicy::Reject:
                            throw std::runtime_error("Ordering: unknown identifier");
                        case MissingPolicy::Ignore:
                            ranks[i] = IgnoreRank;
                            break;
                        case MissingPolicy::AppendAtEnd:
                            ranks[i] = unknownRank;
                            ++counts[unknownRank];
                            ++validCount;
                            break;
                    }
                }
            }

            if (validCount == 0) return;

            std::size_t offset = 0;
            for (std::size_t r = 0; r < bucketCount; r++) {
                const std::size_t c = counts[r];
                counts[r] = offset;
                offset += c;
            }

            outPermutation.resize(validCount);
            for (std::size_t i = 0; i < n; i++) {
                const std::size_t r = ranks[i];
                if (r != IgnoreRank) {
                    outPermutation[counts[r]++] = i;
                }
            }
        }

        template<typename Container>
        std::vector<std::size_t> BuildPermutation(const Container& orderables) const {
            std::vector<std::size_t> permutation;
            BuildPermutation(orderables, permutation);
            return permutation;
        }
    };

    template<typename Container>
    void ApplyPermutation(Container& c, const std::vector<std::size_t>& permutation) {
        Container result;
        result.reserve(permutation.size());
        for (auto idx : permutation)
            result.push_back(std::move(c[idx]));
        c = std::move(result);
    }

    template<typename IdentifierT, typename Container>
    void ApplyOrdering(const Ordering<IdentifierT>& ordering, Container& c) {
        auto permutation = ordering.BuildPermutation(c);
        ApplyPermutation(c, permutation);
    }
}