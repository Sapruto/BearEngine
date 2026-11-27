#pragma once

#include "Blueprint.h"
#include "Logger/Logger.h"
#include "Systems/Core/ISystem.h"

#include <string>
#include <string_view>
#include <unordered_map>

namespace World::Blueprints {
    class BlueprintHub : public Systems::BaseSystem<BlueprintHub> {
    private:
        std::unordered_map<std::string, Blueprint> blueprints;
        std::unordered_map<std::string, BlueprintTree> trees;

        std::unordered_map<BlueprintId, Blueprint*> blueprintsById;
        std::unordered_map<BlueprintId, BlueprintTree*> treesById;

    public:
        static constexpr std::string_view GetSystemNameStatic() { return "BlueprintHub"; }

        BlueprintHub() = default;
        ~BlueprintHub() = default;

        Blueprint& RegisterBlueprint(std::string_view name) {
            std::string key(name);
            auto [it, inserted] = blueprints.try_emplace(key);
            if (!inserted) {
                Logging::LoggerFacade::Warn("Blueprint overwritten: " + key);
                blueprintsById.erase(it->second.GetId());
                it->second = Blueprint{};
            }
            blueprintsById[it->second.GetId()] = &it->second;
            return it->second;
        }

        BlueprintTree& RegisterTree(std::string_view name) {
            std::string key(name);
            auto [it, inserted] = trees.try_emplace(key);
            if (!inserted) {
                Logging::LoggerFacade::Warn("BlueprintTree overwritten: " + key);
                treesById.erase(it->second.GetId());
                it->second = BlueprintTree{};
            }
            treesById[it->second.GetId()] = &it->second;
            return it->second;
        }

        const Blueprint* GetBlueprint(std::string_view name) const {
            auto it = blueprints.find(std::string(name));
            return (it != blueprints.end()) ? &it->second : nullptr;
        }

        const Blueprint* GetBlueprint(BlueprintId id) const {
            auto it = blueprintsById.find(id);
            return (it != blueprintsById.end()) ? it->second : nullptr;
        }

        const BlueprintTree* GetTree(std::string_view name) const {
            auto it = trees.find(std::string(name));
            return (it != trees.end()) ? &it->second : nullptr;
        }

        const BlueprintTree* GetTree(BlueprintId id) const {
            auto it = treesById.find(id);
            return (it != treesById.end()) ? it->second : nullptr;
        }

        Objects::Object* Instantiate(std::string_view name, Scene::Scene& scene) const {
            if (const auto* tree = GetTree(name)) {
                return &tree->Instantiate(scene);
            }
            if (const auto* bp = GetBlueprint(name)) {
                Objects::Object* obj = scene.GetObjectStorage().CreateObject();
                bp->ApplyTo(scene, *obj);
                return obj;
            }
            Logging::LoggerFacade::Error("Blueprint or BlueprintTree not found: " + std::string(name));
            return nullptr;
        }

        Objects::Object* operator()(std::string_view name, Scene::Scene& scene) const {
            return Instantiate(name, scene);
        }

        void Clear() {
            blueprints.clear();
            trees.clear();
            blueprintsById.clear();
            treesById.clear();
        }
    };
}