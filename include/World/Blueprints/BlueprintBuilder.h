#pragma once

#include "Blueprint.h"
#include "BlueprintHub.h"
#include "../Behaviours/ObjectBehaviourModel.h"
#include "../Data/DataContainer.h"
#include "../Data/DataProvider.h"

#include <string_view>
#include <type_traits>
#include <utility>

namespace World::Blueprints {
    class DataBuilder {
    private:
        Blueprint& blueprint;

    public:
        explicit DataBuilder(Blueprint& bp) noexcept : blueprint(bp) {}

        template<Data::PoolData DataT>
        DataBuilder& Add(DataT dataTemplate) {
            blueprint.AddStep([data = std::move(dataTemplate)](Scene::Scene& scene, Objects::Object& obj) {
                auto* provider = scene.GetModelStorage().Get<Data::DataProvider>();
                if (!provider) {
                    Logging::LoggerFacade::Error("DataBuilder: DataProvider not found in Scene");
                    return;
                }

                auto* pool = provider->GetPoolWithType<DataT>();
                if (!pool) {
                    Logging::LoggerFacade::Error("DataBuilder: Pool for DataT not registered in DataProvider");
                    return;
                }

                auto* container = obj.HasModel<Data::DataContainer>()
                    ? obj.GetModel<Data::DataContainer>()
                    : obj.AddModel<Data::DataContainer>();

                const Data::DataId id = pool->AddData(data);
                container->dataIds.push_back(Data::DataKey{ pool->GetPoolId(), id });
            });
            return *this;
        }

        template<Data::PoolData DataT>
        DataBuilder& Set(DataT dataTemplate) {
            blueprint.AddStep([data = std::move(dataTemplate)](Scene::Scene& scene, Objects::Object& obj) {
                auto* provider = scene.GetModelStorage().Get<Data::DataProvider>();
                if (!provider) return;

                auto* pool = provider->GetPoolWithType<DataT>();
                if (!pool) return;

                auto* container = obj.HasModel<Data::DataContainer>()
                    ? obj.GetModel<Data::DataContainer>()
                    : obj.AddModel<Data::DataContainer>();

                const Data::PoolId targetPoolId = pool->GetPoolId();
                for (const auto& key : container->dataIds) {
                    if (key.poolId == targetPoolId) {
                        if (DataT* existing = pool->GetDataPtr(key.dataId)) {
                            *existing = data;
                            return;
                        }
                    }
                }

                const Data::DataId id = pool->AddData(data);
                container->dataIds.push_back(Data::DataKey{ targetPoolId, id });
            });
            return *this;
        }
    };

    class BehaviourBuilder {
    private:
        Blueprint& blueprint;

    public:
        explicit BehaviourBuilder(Blueprint& bp) noexcept : blueprint(bp) {}

        template<typename BehaviourT, typename... Args>
            requires std::is_base_of_v<Behaviours::MonoBehaviour, BehaviourT>
        BehaviourBuilder& Add(Args... args) {
            blueprint.AddStep([args...](Scene::Scene&, Objects::Object& obj) {
                auto* model = obj.HasModel<Behaviours::ObjectBehaviourModel>()
                    ? obj.GetModel<Behaviours::ObjectBehaviourModel>()
                    : obj.AddModel<Behaviours::ObjectBehaviourModel>();

                model->Add<BehaviourT>(args...);
            });
            return *this;
        }

        template<typename BehaviourT, typename Fn>
            requires std::is_base_of_v<Behaviours::MonoBehaviour, BehaviourT>
        BehaviourBuilder& Configure(Fn&& fn) {
            blueprint.AddStep([fn = std::forward<Fn>(fn)](Scene::Scene&, Objects::Object& obj) {
                if (auto* model = obj.GetModel<Behaviours::ObjectBehaviourModel>()) {
                    if (auto* script = model->Get<BehaviourT>()) {
                        fn(*script);
                    }
                }
            });
            return *this;
        }
    };

    class BlueprintBuilder {
    private:
        BlueprintHub& hub;
        Blueprint& target;

    public:
        BlueprintBuilder(BlueprintHub& hub_, Blueprint& target_) noexcept
            : hub(hub_), target(target_) {}

        BlueprintBuilder& From(std::string_view baseName) {
            if (const Blueprint* base = hub.GetBlueprint(baseName)) {
                target.AddStep([base](Scene::Scene& scene, Objects::Object& obj) {
                    base->ApplyTo(scene, obj);
                });
            }
            return *this;
        }

        template<typename Fn>
        BlueprintBuilder& Data(Fn&& fn) {
            DataBuilder db(target);
            fn(db);
            return *this;
        }

        template<typename Fn>
        BlueprintBuilder& Behaviours(Fn&& fn) {
            BehaviourBuilder bb(target);
            fn(bb);
            return *this;
        }

        template<Models::IsObjectModel ModelT, typename... Args>
        BlueprintBuilder& Model(Args... args) {
            target.AddStep([args...](Scene::Scene&, Objects::Object& obj) {
                obj.AddModel<ModelT>(args...);
            });
            return *this;
        }

        Blueprint& Get() noexcept { return target; }
    };

    class TreeBuilder {
    private:
        BlueprintHub& hub;
        BlueprintNode& node;

    public:
        TreeBuilder(BlueprintHub& hub_, BlueprintNode& node_) noexcept
            : hub(hub_), node(node_) {}

        TreeBuilder& From(std::string_view baseName) {
            if (const Blueprint* base = hub.GetBlueprint(baseName)) {
                node.blueprint.AddStep([base](Scene::Scene& scene, Objects::Object& obj) {
                    base->ApplyTo(scene, obj);
                });
            }
            return *this;
        }

        template<typename Fn>
        TreeBuilder& Data(Fn&& fn) {
            DataBuilder db(node.blueprint);
            fn(db);
            return *this;
        }

        template<typename Fn>
        TreeBuilder& Behaviours(Fn&& fn) {
            BehaviourBuilder bb(node.blueprint);
            fn(bb);
            return *this;
        }

        template<typename Fn>
        TreeBuilder& Child(Fn&& fn) {
            BlueprintNode& childNode = node.children.emplace_back();
            TreeBuilder childBuilder(hub, childNode);
            fn(childBuilder);
            return *this;
        }

        TreeBuilder& ChildTree(std::string_view treeName) {
            if (const BlueprintTree* subTree = hub.GetTree(treeName)) {
                node.children.push_back(subTree->GetRoot());
            }
            return *this;
        }

        BlueprintNode& GetNode() noexcept { return node; }
    };

    inline BlueprintBuilder DefineBlueprint(BlueprintHub& hub, std::string_view name) {
        return BlueprintBuilder(hub, hub.RegisterBlueprint(name));
    }

    inline TreeBuilder DefineTree(BlueprintHub& hub, std::string_view name) {
        return TreeBuilder(hub, hub.RegisterTree(name).GetRoot());
    }
}