#pragma once

#include "MonitoredArea.h"

#include <unordered_map>

namespace World::Topology {
    class WorldTopology {
    private:
        std::unordered_map<MonitoredAreaId, MonitoredArea> areas;
        MonitoredAreaId activeAreaId = 0;

    public:
        MonitoredArea& CreateArea() {
            MonitoredArea area;
            MonitoredAreaId id = area.GetId();
            auto [it, _] = areas.emplace(id, std::move(area));
            if (activeAreaId == 0) {
                activeAreaId = id;
            }
            return it->second;
        }

        void RemoveArea(MonitoredAreaId id) {
            areas.erase(id);
            if (activeAreaId == id) {
                activeAreaId = areas.empty() ? 0 : areas.begin()->first;
            }
        }

        void SetActiveArea(MonitoredAreaId id) noexcept {
            if (areas.contains(id)) {
                activeAreaId = id;
            }
        }

        MonitoredArea* GetActiveArea() noexcept {
            auto it = areas.find(activeAreaId);
            return (it != areas.end()) ? &it->second : nullptr;
        }

        const MonitoredArea* GetActiveArea() const noexcept {
            auto it = areas.find(activeAreaId);
            return (it != areas.end()) ? &it->second : nullptr;
        }

        MonitoredArea* GetArea(MonitoredAreaId id) noexcept {
            auto it = areas.find(id);
            return (it != areas.end()) ? &it->second : nullptr;
        }

        const auto& GetAllAreas() const noexcept { return areas; }
    };
}