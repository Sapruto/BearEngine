#pragma once

#include "TopologyContext.h"
#include "General/TypeGeneration/TypeId.h"

#include <type_traits>

namespace World::Topology {
    template<typename Derived>
    class TopologyNodeT {
    private:
        MonitoredArea* ownerArea = nullptr;
        NodeId nodeId = InvalidNodeId;

        void Attach() {
            if (auto* area = TopologyContext::TryGetActiveArea()) {
                ownerArea = area;
                nodeId = ownerArea->RegisterNode(
                    General::Typing::GetTypeId<Derived>(),
                    static_cast<Derived*>(this)
                );

                if (NodeId parentId = TopologyContext::GetCurrentParentId(); parentId != InvalidNodeId) {
                    ownerArea->Link(parentId, nodeId);
                }
            }
        }

        void Detach() noexcept {
            if (ownerArea && nodeId != InvalidNodeId) {
                ownerArea->UnregisterNode(nodeId);
                ownerArea = nullptr;
                nodeId = InvalidNodeId;
            }
        }

    protected:
        TopologyNodeT() {
            static_assert(std::is_base_of_v<TopologyNodeT, Derived>, "Derived must inherit from TopologyNodeT<Derived>");
            Attach();
        }

        TopologyNodeT(const TopologyNodeT&) {
            Attach();
        }

        TopologyNodeT(TopologyNodeT&& other) noexcept
            : ownerArea(other.ownerArea), nodeId(other.nodeId) {
            other.ownerArea = nullptr;
            other.nodeId = InvalidNodeId;
            if (ownerArea && nodeId != InvalidNodeId) {
                ownerArea->UpdateInstance(nodeId, static_cast<Derived*>(this));
            }
        }

        TopologyNodeT& operator=(const TopologyNodeT&) = default;

        TopologyNodeT& operator=(TopologyNodeT&& other) noexcept {
            if (this != &other) {
                Detach();
                ownerArea = other.ownerArea;
                nodeId = other.nodeId;
                other.ownerArea = nullptr;
                other.nodeId = InvalidNodeId;
                if (ownerArea && nodeId != InvalidNodeId) {
                    ownerArea->UpdateInstance(nodeId, static_cast<Derived*>(this));
                }
            }
            return *this;
        }

        ~TopologyNodeT() noexcept {
            Detach();
        }

    public:
        [[nodiscard]] NodeId GetTopologyNodeId() const noexcept { return nodeId; }

        [[nodiscard]] TopologyContext::ParentScope MakeParentScope() const {
            return TopologyContext::ParentScope(nodeId);
        }
    };
}