#pragma once

#include "WorldTopology.h"

#include <vector>
#include <cassert>

namespace World::Topology {
    class TopologyContext {
    private:
        inline static thread_local WorldTopology* current = nullptr;
        inline static thread_local std::vector<NodeId> parentStack{};

    public:
        class [[nodiscard]] Scope {
        private:
            WorldTopology* previous;

        public:
            explicit Scope(WorldTopology* topology) noexcept : previous(current) {
                current = topology;
            }

            ~Scope() noexcept {
                current = previous;
            }

            Scope(const Scope&) = delete;
            Scope& operator=(const Scope&) = delete;
            Scope(Scope&&) = delete;
            Scope& operator=(Scope&&) = delete;
        };

        class [[nodiscard]] ParentScope {
        private:
            bool pushed = false;

        public:
            explicit ParentScope(NodeId parentId) {
                if (parentId != InvalidNodeId) {
                    parentStack.push_back(parentId);
                    pushed = true;
                }
            }

            ~ParentScope() noexcept {
                if (pushed && !parentStack.empty()) {
                    parentStack.pop_back();
                }
            }

            ParentScope(const ParentScope&) = delete;
            ParentScope& operator=(const ParentScope&) = delete;
            ParentScope(ParentScope&&) = delete;
            ParentScope& operator=(ParentScope&&) = delete;
        };

        [[nodiscard]] static WorldTopology* TryGet() noexcept {
            return current;
        }

        [[nodiscard]] static WorldTopology& Get() noexcept {
            assert(current != nullptr && "TopologyContext::Scope is not set in this thread");
            return *current;
        }

        [[nodiscard]] static MonitoredArea* TryGetActiveArea() noexcept {
            return current ? current->GetActiveArea() : nullptr;
        }

        [[nodiscard]] static NodeId GetCurrentParentId() noexcept {
            return parentStack.empty() ? InvalidNodeId : parentStack.back();
        }
    };
}