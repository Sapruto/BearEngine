#pragma once

#include "../Objects/Object.h"
#include "World/Scene/Scene.h"

#include <atomic>
#include <cstdint>
#include <functional>

namespace World::Blueprints {
    using BlueprintId = uint32_t;

    class Blueprint {
    public:
        using BuildStep = std::function<void(Scene::Scene&, Objects::Object&)>;

    private:
        BlueprintId id = 0;

        std::vector<BuildStep> steps;

        inline static std::atomic<BlueprintId> nextId = 0;

    public:
        Blueprint() : id(nextId.fetch_add(1)) {}

        void AddStep(BuildStep step) {
            steps.push_back(step);
        }

        void ApplyTo(Scene::Scene& scene, Objects::Object& object) const {
            for (auto& step : steps) {
                step(scene, object);
            }
        }

        void Instantiate(Scene::Scene& scene) const {
            Objects::Object& object = *(scene.GetObjectStorage().CreateObject());
            ApplyTo(scene, object);
        }

        BlueprintId GetId() const noexcept { return id; }
    };

    struct BlueprintNode {
        Blueprint blueprint;
        std::vector<BlueprintNode> children;
    };

    class BlueprintTree {
    public:
        using Edge = std::pair<Objects::Object*, Objects::Object*>;

    private:
        BlueprintId id = 0;

        BlueprintNode root;

        inline static std::atomic<BlueprintId> nextId = 0;

        Objects::Object* CreateNode(Scene::Scene& scene, const BlueprintNode& node, Objects::Object* parent, std::vector<Edge>& edges) const {
            Objects::Object* object = scene.GetObjectStorage().CreateObject();
            node.blueprint.ApplyTo(scene, *object);

            if (parent) {
                edges.push_back({parent, object});
            }

            for (auto& child : node.children) {
                CreateNode(scene, child, object, edges);
            }

            return object;
        }

    public:
        BlueprintTree() : id(nextId.fetch_add(1)) {}

        BlueprintNode& GetRoot() {
            return root;
        }

        const BlueprintNode& GetRoot() const {
            return root;
        }

        Objects::Object& Instantiate(Scene::Scene& scene) const {
            std::vector<Edge> edges;
            Objects::Object* rootObject = CreateNode(scene, root, nullptr, edges);
            scene.GetHierarchy().AddFromTree(edges);
            return *rootObject;
        }

        BlueprintId GetId() const noexcept { return id; }
    };
}