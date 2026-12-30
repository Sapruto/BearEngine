#pragma once

#include "../Core/IBroadphase.h"
#include "Math/Geometry/AABB.h"
#include "Math/Vector/Vector3.h"
#include "World/Data/Types.h"

#include <vector>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <cmath>

namespace Collisions {
    class DynamicBVHBroadphase final : public IBroadphase {
    private:
        static constexpr int NullNode = -1;

        struct Node {
            AABB_3D aabb{};
            World::Data::DataKey shapeKey{};

            int parent = NullNode;
            int child1 = NullNode;
            int child2 = NullNode;

            int height = 0;
            bool IsLeaf() const { return child1 == NullNode; }
        };

        struct DataKeyHash {
            size_t operator()(const World::Data::DataKey& k) const noexcept {
                size_t h1 = std::hash<World::Data::DataId>{}(k.dataId);
                size_t h2 = std::hash<World::Data::PoolId>{}(k.poolId);
                return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
            }
        };

        float fatMargin;
        int root = NullNode;

        std::vector<Node> nodes;
        int freeList = NullNode;

        std::unordered_map<World::Data::DataKey, int, DataKeyHash> keyToNode;
        std::unordered_set<World::Data::DataKey, DataKeyHash> activeKeysBuffer;
        std::vector<World::Data::DataKey> keysToRemoveBuffer;

        std::vector<int> queryStack;
        std::vector<BroadphasePair> pairs;

        static AABB_3D ExpandAABB(const AABB_3D& box, float margin) {
            const Vector3f ext(margin, margin, margin);
            return AABB_3D{ box.min - ext, box.max + ext };
        }

        static AABB_3D CombineAABB(const AABB_3D& a, const AABB_3D& b) {
            return AABB_3D{
                Vector3f(std::min(a.min.x, b.min.x), std::min(a.min.y, b.min.y), std::min(a.min.z, b.min.z)),
                Vector3f(std::max(a.max.x, b.max.x), std::max(a.max.y, b.max.y), std::max(a.max.z, b.max.z))
            };
        }

        static bool ContainsAABB(const AABB_3D& outer, const AABB_3D& inner) {
            return (outer.min.x <= inner.min.x && outer.max.x >= inner.max.x) &&
                    (outer.min.y <= inner.min.y && outer.max.y >= inner.max.y) &&
                    (outer.min.z <= inner.min.z && outer.max.z >= inner.max.z);
        }

        static bool OverlapAABB(const AABB_3D& a, const AABB_3D& b) {
            return (a.min.x <= b.max.x && a.max.x >= b.min.x) &&
                    (a.min.y <= b.max.y && a.max.y >= b.min.y) &&
                    (a.min.z <= b.max.z && a.max.z >= b.min.z);
        }

        static float SurfaceArea(const AABB_3D& box) {
            const Vector3f d = box.max - box.min;
            return 2.0f * (d.x * d.y + d.y * d.z + d.z * d.x);
        }

        int AllocateNode() {
            if (freeList == NullNode) {
                const int oldSize = static_cast<int>(nodes.size());
                const int newSize = oldSize == 0 ? 64 : oldSize * 2;
                nodes.resize(newSize);

                for (int i = oldSize; i < newSize - 1; i++) {
                    nodes[i].parent = i + 1;
                    nodes[i].height = -1;
                }
                nodes[newSize - 1].parent = NullNode;
                nodes[newSize - 1].height = -1;
                freeList = oldSize;
            }

            const int nodeId = freeList;
            freeList = nodes[nodeId].parent;

            nodes[nodeId].parent = NullNode;
            nodes[nodeId].child1 = NullNode;
            nodes[nodeId].child2 = NullNode;
            nodes[nodeId].height = 0;
            return nodeId;
        }

        void FreeNode(int nodeId) {
            nodes[nodeId].parent = freeList;
            nodes[nodeId].height = -1;
            freeList = nodeId;
        }
        void InsertLeaf(int leaf) {
            if (root == NullNode) {
                root = leaf;
                nodes[root].parent = NullNode;
                return;
            }

            const AABB_3D leafAABB = nodes[leaf].aabb;
            int index = root;

            while (!nodes[index].IsLeaf()) {
                const int child1 = nodes[index].child1;
                const int child2 = nodes[index].child2;

                const float area = SurfaceArea(nodes[index].aabb);
                const AABB_3D combinedAABB = CombineAABB(nodes[index].aabb, leafAABB);
                const float combinedArea = SurfaceArea(combinedAABB);

                const float cost = 2.0f * combinedArea;
                const float inheritanceCost = 2.0f * (combinedArea - area);

                float cost1 = 0.0f;
                if (nodes[child1].IsLeaf()) {
                    cost1 = SurfaceArea(CombineAABB(leafAABB, nodes[child1].aabb)) + inheritanceCost;
                }
                else {
                    const float oldArea = SurfaceArea(nodes[child1].aabb);
                    const float newArea = SurfaceArea(CombineAABB(leafAABB, nodes[child1].aabb));
                    cost1 = (newArea - oldArea) + inheritanceCost;
                }

                float cost2 = 0.0f;
                if (nodes[child2].IsLeaf()) {
                    cost2 = SurfaceArea(CombineAABB(leafAABB, nodes[child2].aabb)) + inheritanceCost;
                }
                else {
                    const float oldArea = SurfaceArea(nodes[child2].aabb);
                    const float newArea = SurfaceArea(CombineAABB(leafAABB, nodes[child2].aabb));
                    cost2 = (newArea - oldArea) + inheritanceCost;
                }

                if (cost < cost1 && cost < cost2) {
                    break;
                }

                index = (cost1 < cost2) ? child1 : child2;
            }

            const int sibling = index;
            const int oldParent = nodes[sibling].parent;
            const int newParent = AllocateNode();

            nodes[newParent].parent = oldParent;
            nodes[newParent].aabb = CombineAABB(leafAABB, nodes[sibling].aabb);
            nodes[newParent].height = nodes[sibling].height + 1;
            nodes[newParent].child1 = sibling;
            nodes[newParent].child2 = leaf;

            nodes[sibling].parent = newParent;
            nodes[leaf].parent = newParent;

            if (oldParent != NullNode) {
                if (nodes[oldParent].child1 == sibling) {
                    nodes[oldParent].child1 = newParent;
                }
                else {
                    nodes[oldParent].child2 = newParent;
                }
            }
            else {
                root = newParent;
            }

            index = nodes[leaf].parent;
            while (index != NullNode) {
                index = Balance(index);

                const int c1 = nodes[index].child1;
                const int c2 = nodes[index].child2;

                nodes[index].height = 1 + std::max(nodes[c1].height, nodes[c2].height);
                nodes[index].aabb = CombineAABB(nodes[c1].aabb, nodes[c2].aabb);

                index = nodes[index].parent;
            }
        }

        void RemoveLeaf(int leaf) {
            if (leaf == root) {
                root = NullNode;
                return;
            }

            const int parent = nodes[leaf].parent;
            const int grandParent = nodes[parent].parent;
            const int sibling = (nodes[parent].child1 == leaf) ? nodes[parent].child2 : nodes[parent].child1;

            if (grandParent != NullNode) {
                if (nodes[grandParent].child1 == parent) {
                    nodes[grandParent].child1 = sibling;
                }
                else {
                    nodes[grandParent].child2 = sibling;
                }
                nodes[sibling].parent = grandParent;
                FreeNode(parent);

                int index = grandParent;
                while (index != NullNode) {
                    index = Balance(index);

                    const int c1 = nodes[index].child1;
                    const int c2 = nodes[index].child2;

                    nodes[index].aabb = CombineAABB(nodes[c1].aabb, nodes[c2].aabb);
                    nodes[index].height = 1 + std::max(nodes[c1].height, nodes[c2].height);

                    index = nodes[index].parent;
                }
            }
            else {
                root = sibling;
                nodes[sibling].parent = NullNode;
                FreeNode(parent);
            }
        }

        int Balance(int iA) {
            Node& A = nodes[iA];
            if (A.IsLeaf() || A.height < 2) {
                return iA;
            }

            const int iB = A.child1;
            const int iC = A.child2;
            Node& B = nodes[iB];
            Node& C = nodes[iC];

            const int balance = C.height - B.height;

            if (balance > 1) {
                const int iF = C.child1;
                const int iG = C.child2;
                Node& F = nodes[iF];
                Node& G = nodes[iG];

                C.child1 = iA;
                C.parent = A.parent;
                A.parent = iC;

                if (C.parent != NullNode) {
                    if (nodes[C.parent].child1 == iA) {
                        nodes[C.parent].child1 = iC;
                    }
                    else {
                        nodes[C.parent].child2 = iC;
                    }
                }
                else {
                    root = iC;
                }

                if (F.height > G.height) {
                    C.child2 = iF;
                    A.child2 = iG;
                    G.parent = iA;
                    A.aabb = CombineAABB(B.aabb, G.aabb);
                    C.aabb = CombineAABB(A.aabb, F.aabb);
                    A.height = 1 + std::max(B.height, G.height);
                    C.height = 1 + std::max(A.height, F.height);
                }
                else {
                    C.child2 = iG;
                    A.child2 = iF;
                    F.parent = iA;
                    A.aabb = CombineAABB(B.aabb, F.aabb);
                    C.aabb = CombineAABB(A.aabb, G.aabb);
                    A.height = 1 + std::max(B.height, F.height);
                    C.height = 1 + std::max(A.height, G.height);
                }
                return iC;
            }

            if (balance < -1) {
                const int iD = B.child1;
                const int iE = B.child2;
                Node& D = nodes[iD];
                Node& E = nodes[iE];

                B.child1 = iA;
                B.parent = A.parent;
                A.parent = iB;

                if (B.parent != NullNode) {
                    if (nodes[B.parent].child1 == iA) {
                        nodes[B.parent].child1 = iB;
                    }
                    else {
                        nodes[B.parent].child2 = iB;
                    }
                }
                else {
                    root = iB;
                }

                if (D.height > E.height) {
                    B.child2 = iD;
                    A.child1 = iE;
                    E.parent = iA;
                    A.aabb = CombineAABB(C.aabb, E.aabb);
                    B.aabb = CombineAABB(A.aabb, D.aabb);
                    A.height = 1 + std::max(C.height, E.height);
                    B.height = 1 + std::max(A.height, D.height);
                }
                else {
                    B.child2 = iE;
                    A.child1 = iD;
                    D.parent = iA;
                    A.aabb = CombineAABB(C.aabb, D.aabb);
                    B.aabb = CombineAABB(A.aabb, E.aabb);
                    A.height = 1 + std::max(C.height, D.height);
                    B.height = 1 + std::max(A.height, E.height);
                }
                return iB;
            }

            return iA;
        }
    public:
        explicit DynamicBVHBroadphase(float fatAABBMargin = 0.2f)
            : fatMargin(fatAABBMargin) {
            queryStack.reserve(256);
        }

        void SetFatMargin(float margin) { fatMargin = margin; }
        float GetFatMargin() const { return fatMargin; }

        void Update(std::span<const BroadphaseEntry> entries) override {
            activeKeysBuffer.clear();
            activeKeysBuffer.reserve(entries.size());

            for (const auto& entry : entries) {
                activeKeysBuffer.insert(entry.shapeKey);

                auto it = keyToNode.find(entry.shapeKey);
                if (it == keyToNode.end()) {
                    const int nodeId = AllocateNode();
                    nodes[nodeId].aabb = ExpandAABB(entry.aabb, fatMargin);
                    nodes[nodeId].shapeKey = entry.shapeKey;
                    InsertLeaf(nodeId);
                    keyToNode[entry.shapeKey] = nodeId;
                }
                else {
                    const int nodeId = it->second;
                    if (!ContainsAABB(nodes[nodeId].aabb, entry.aabb)) {
                        RemoveLeaf(nodeId);
                        nodes[nodeId].aabb = ExpandAABB(entry.aabb, fatMargin);
                        InsertLeaf(nodeId);
                    }
                }
            }

            keysToRemoveBuffer.clear();
            for (const auto& [key, nodeId] : keyToNode) {
                if (activeKeysBuffer.find(key) == activeKeysBuffer.end()) {
                    RemoveLeaf(nodeId);
                    FreeNode(nodeId);
                    keysToRemoveBuffer.push_back(key);
                }
            }

            for (const auto& key : keysToRemoveBuffer) {
                keyToNode.erase(key);
            }
        }

        std::span<const BroadphasePair> ComputePairs() override {
            pairs.clear();
            if (root == NullNode) {
                return pairs;
            }

            for (const auto& [keyA, nodeA] : keyToNode) {
                const AABB_3D& aabbA = nodes[nodeA].aabb;

                queryStack.clear();
                queryStack.push_back(root);

                while (!queryStack.empty()) {
                    const int currentId = queryStack.back();
                    queryStack.pop_back();

                    if (currentId == NullNode) {
                        continue;
                    }

                    const Node& current = nodes[currentId];
                    if (!OverlapAABB(aabbA, current.aabb)) {
                        continue;
                    }

                    if (current.IsLeaf()) {
                        if (keyA < current.shapeKey) {
                            pairs.push_back(BroadphasePair{ keyA, current.shapeKey });
                        }
                    }
                    else {
                        queryStack.push_back(current.child1);
                        queryStack.push_back(current.child2);
                    }
                }
            }

            return pairs;
        }
    };
}