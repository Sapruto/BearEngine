#include "World/Scene/ObjectFinder.h"

void ObjectFinder::Invalidate() {
    for (auto& cache : queryCache) {
        cache.valid = false;
    }
}

void ObjectFinder::Clear() {
    queryCache.clear();
}