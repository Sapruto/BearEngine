#pragma once

#include "General/TypeGeneration/TypeId.h"

#include <atomic>
#include <cstdint>
#include <vector>
#include <unordered_map>
#include <algorithm>

namespace World::Topology {
    using MonitoredAreaId = std::uint64_t;
    using NodeId = std::uint64_t;

    inline constexpr NodeId InvalidNodeId = 0;

    struct TopologyNode {
        NodeId id = InvalidNodeId;
        General::Typing::TypeId typeId = 0;
        void* instance = nullptr;
        std::vector<NodeId> parents;
        std::vector<NodeId> childrens;
    };

    class MonitoredArea {
    private:
        MonitoredAreaId id;
        std::vector<TopologyNode> nodes;
        std::unordered_map<NodeId, std::size_t> idToIndex;

        inline static std::atomic<MonitoredAreaId> nextAreaId = 1;
        inline static std::atomic<NodeId> nextNodeId = 1;

        TopologyNode* FindNode(NodeId targetId) noexcept {
            auto it = idToIndex.find(targetId);
            return (it != idToIndex.end()) ? &nodes[it->second] : nullptr;
        }

    public:
        MonitoredArea() : id(nextAreaId.fetch_add(1, std::memory_order_relaxed)) {}

        MonitoredAreaId GetId() const noexcept { return id; }

        const std::vector<TopologyNode>& GetNodes() const noexcept { return nodes; }

        const TopologyNode* GetNode(NodeId targetId) const noexcept {
            auto it = idToIndex.find(targetId);
            return (it != idToIndex.end()) ? &nodes[it->second] : nullptr;
        }

        NodeId RegisterNode(General::Typing::TypeId typeId, void* instance) {
            NodeId newId = nextNodeId.fetch_add(1, std::memory_order_relaxed);
            std::size_t index = nodes.size();

            nodes.push_back(TopologyNode{
                .id = newId,
                .typeId = typeId,
                .instance = instance,
                .parents = {},
                .childrens = {}
            });
            idToIndex.emplace(newId, index);
            return newId;
        }

        void UpdateInstance(NodeId targetId, void* newInstance) noexcept {
            if (auto* node = FindNode(targetId)) {
                node->instance = newInstance;
            }
        }

        void Link(NodeId parentId, NodeId childId) {
            if (parentId == InvalidNodeId || childId == InvalidNodeId || parentId == childId) return;

            auto* parent = FindNode(parentId);
            auto* child = FindNode(childId);
            if (!parent || !child) return;

            if (std::ranges::find(parent->childrens, childId) == parent->childrens.end()) {
                parent->childrens.push_back(childId);
            }
            if (std::ranges::find(child->parents, parentId) == child->parents.end()) {
                child->parents.push_back(parentId);
            }
        }

        void Unlink(NodeId parentId, NodeId childId) {
            if (auto* parent = FindNode(parentId)) {
                std::erase(parent->childrens, childId);
            }
            if (auto* child = FindNode(childId)) {
                std::erase(child->parents, parentId);
            }
        }

        void UnregisterNode(NodeId targetId) {
            auto it = idToIndex.find(targetId);
            if (it == idToIndex.end()) return;

            std::size_t removeIdx = it->second;
            TopologyNode& nodeToRemove = nodes[removeIdx];

            for (NodeId pId : nodeToRemove.parents) {
                if (auto* parent = FindNode(pId)) {
                    std::erase(parent->childrens, targetId);
                }
            }
            for (NodeId cId : nodeToRemove.childrens) {
                if (auto* child = FindNode(cId)) {
                    std::erase(child->parents, targetId);
                }
            }

            std::size_t lastIdx = nodes.size() - 1;
            if (removeIdx != lastIdx) {
                NodeId movedNodeId = nodes[lastIdx].id;
                nodes[removeIdx] = std::move(nodes[lastIdx]);
                idToIndex[movedNodeId] = removeIdx;
            }

            nodes.pop_back();
            idToIndex.erase(it);
        }
    };
}