#pragma once

#include "../../../Core/IPhysicSimulator.h"
#include "../../SimulatorLayers.h"
#include "Domains/Transform/3D/Transform3D.h"
#include "Domains/Transform/3D/TransformDomain3D.h"
#include "World/Data/DataContext.h"
#include "World/Data/Types.h"
#include "TransformFeature.h"
#include "TransformEvent.h"

#include <unordered_map>

namespace Physic::Transform {
    class TransformSimulator : public IPhysicSimulator {
    private:
        std::unordered_map<Body::BodyId, TransformEvent> pending;
        std::unordered_map<Body::BodyId, World::Data::DataKey> bodyToTransform;
        size_t subscriptionId = 0;

        void OnTransformEvent(const TransformEvent& e) {
            if (e.bodyId == 0) return;

            auto& slot = pending[e.bodyId];
            slot.changePosition = slot.changePosition + e.changePosition;
            slot.changeScale = slot.changeScale + e.changeScale;
            slot.changeRotation = slot.changeRotation * e.changeRotation;
        }

    public:
        TransformSimulator() { SetLayer(SimulatorLayers::CORE); }

        void BindBodyTransform(Body::BodyId bodyId, World::Data::DataKey transformKey) {
            bodyToTransform[bodyId] = transformKey;
        }

        void UnbindBodyTransform(Body::BodyId bodyId) {
            bodyToTransform.erase(bodyId);
        }

        void StartSimulation() override {
            subscriptionId = GetEventBus().Subscribe<TransformEvent>(
                [this](const TransformEvent& e) { OnTransformEvent(e); },
                Events::EventDispatchMode::Immediate);
        }

        void BeginFrameSimulation() override {
            auto& dataContext = World::Data::DataContext::Get();
            auto& bodies = GetBodyRegistry().GetAllBodies();

            World::Data::PoolId lastPoolId{};
            ::Transform::TransformDomain3D* lastDomain = nullptr;

            for (auto& body : bodies) {
                auto* feature = body.GetFeatureOfType<TransformFeature>();
                if (!feature) continue;

                auto tfIt = bodyToTransform.find(body.GetId());
                if (tfIt == bodyToTransform.end()) continue;

                const World::Data::DataKey tfKey = tfIt->second;
                if (tfKey.poolId != lastPoolId || !lastDomain) {
                    lastPoolId = tfKey.poolId;
                    lastDomain = dataContext.GetPool<::Transform::TransformDomain3D>(lastPoolId);
                }
                if (!lastDomain) continue;

                const World::Data::DataId tfId = tfKey.dataId;
                feature->position = lastDomain->GetGlobalPosition(tfId);
                feature->scale = lastDomain->GetGlobalScale(tfId);
                feature->rotation = lastDomain->GetGlobalRotation(tfId);
            }
        }

        void EndFrameSimulation() override {
            auto& dataContext = World::Data::DataContext::Get();
            auto& bodies = GetBodyRegistry().GetAllBodies();

            World::Data::PoolId lastPoolId{};
            ::Transform::TransformDomain3D* lastDomain = nullptr;

            for (auto& body : bodies) {
                auto* feature = body.GetFeatureOfType<TransformFeature>();
                if (!feature) continue;
                if (feature->isConst) continue;

                auto tfIt = bodyToTransform.find(body.GetId());
                if (tfIt == bodyToTransform.end()) continue;

                const World::Data::DataKey tfKey = tfIt->second;
                if (tfKey.poolId != lastPoolId || !lastDomain) {
                    lastPoolId = tfKey.poolId;
                    lastDomain = dataContext.GetPool<::Transform::TransformDomain3D>(lastPoolId);
                }
                if (!lastDomain) continue;

                auto it = pending.find(body.GetId());
                if (it != pending.end()) {
                    const auto& e = it->second;
                    feature->position = feature->position + e.changePosition;
                    feature->scale = feature->scale + e.changeScale;
                    feature->rotation = (e.changeRotation * feature->rotation).Normalized();
                    pending.erase(it);
                }

                const World::Data::DataId tfId = tfKey.dataId;
                lastDomain->SetGlobalPositionAsLocal(tfId, feature->position);
                lastDomain->SetGlobalScaleAsLocal(tfId, feature->scale);
                lastDomain->SetGlobalRotationAsLocal(tfId, feature->rotation);
            }

            pending.clear();
        }

        void DestroySimulation() override {
            if (subscriptionId != 0) {
                GetEventBus().Unsubscribe<TransformEvent>(subscriptionId);
                subscriptionId = 0;
            }
            pending.clear();
            bodyToTransform.clear();
        }
    };
}