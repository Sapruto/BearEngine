#pragma once

#include "Parsing/Translation/IClassCreator.h"
#include "Parsing/Translation/ClassTranslator.h"
#include "World/Topology/MonitoredArea.h"
#include "World/Topology/TopologyNodeT.h"
#include "General/TypeGeneration/TypeId.h"

#include <vector>

namespace Serialization::Parsing::Bindings {
    template<typename T>
    class TopologyClassCreator final : public IClassCreator {
    private:
        World::Topology::MonitoredArea& area;

    public:
        explicit TopologyClassCreator(World::Topology::MonitoredArea& a) noexcept : area(a) {}

        void* Create() override { return new T(); }
        void Destroy(void* instance) override { delete static_cast<T*>(instance); }

        void Attach(void* instance, const std::vector<void*>& parents) override {
            auto* node = static_cast<T*>(instance);
            auto nodeId = node->GetTopologyNodeId();
            if (nodeId == World::Topology::InvalidNodeId) {
                nodeId = area.RegisterNode(General::Typing::GetTypeId<T>(), instance);
            }
            for (void* parentRaw : parents) {
                for (const auto& areaNode : area.GetNodes()) {
                    if (areaNode.instance == parentRaw) {
                        area.Link(areaNode.id, nodeId);
                        break;
                    }
                }
            }
        }

        void Detach(void* instance, const std::vector<void*>&) override {
            auto* node = static_cast<T*>(instance);
            auto nodeId = node->GetTopologyNodeId();
            if (nodeId != World::Topology::InvalidNodeId) {
                area.UnregisterNode(nodeId);
            }
        }
    };

    template<typename T>
    void RegisterTopologyBinding(ClassTranslator& ct, World::Topology::MonitoredArea& area) {
        ct.RegisterCustom<T>(std::make_unique<TopologyClassCreator<T>>(area));
    }
}