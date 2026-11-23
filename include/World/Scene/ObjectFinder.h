#pragma once

#include <string>
#include <vector>
#include <utility>

class Object;

class ObjectFinder {
public:
    using TypeId = const void*;

    template<typename T>
    static TypeId TypeTag() {
        static const char tag = 0;
        return &tag;
    }

    struct CachedQuery {
        TypeId type = nullptr;
        std::vector<Object*> results;
        bool valid = false;

        CachedQuery(TypeId t, std::vector<Object*> r)
            : type(t), results(std::move(r)), valid(true) {}
    };

private:
    std::vector<CachedQuery> queryCache;

public:
    ObjectFinder() = default;

    template<typename T, typename Provider>
    std::vector<Object*> Find(Provider&& provider) {
        const TypeId type = TypeTag<T>();

        for (auto& cache : queryCache) {
            if (cache.type == type && cache.valid) {
                return cache.results;
            }
        }

        std::vector<Object*> result = provider();

        for (auto& cache : queryCache) {
            if (cache.type == type) {
                cache.results = result;
                cache.valid = true;
                return cache.results;
            }
        }
        queryCache.emplace_back(type, std::move(result));
        return queryCache.back().results;
    }

    void Invalidate();
    void Clear();
};