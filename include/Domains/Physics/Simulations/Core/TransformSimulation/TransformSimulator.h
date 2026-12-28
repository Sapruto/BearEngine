#pragma once

#include "../../../Core/IPhysicSimulator.h"
#include "../../SimulatorLayers.h"
#include "Domains/Transform/3D/Transform3D.h"
#include "Transform/3D/TransformDomain3D.h"
#include "TransformFeature.h"
#include "TransformEvent.h"

#include <unordered_map>
#include <vector>

namespace Physic::Transform {
    class TransformSimulator : public IPhysicSimulator {
    private:
        std::unordered_map<Body::BodyId, TransformEvent> pending;
        size_t subscriptionId = 0;

        ::Transform::TransformDomain3D* transformDomain;

        void OnTransformEvent(const TransformEvent& e) {
            if (e.bodyId == 0) return;

            auto& slot = pending[e.bodyId];
            slot.changePosition = slot.changePosition + e.changePosition;
            slot.changeScale = slot.changeScale + e.changeScale;
            slot.changeRotation = slot.changeRotation * e.changeRotation;
        }

    public:
        TransformSimulator() { SetLayer(SimulatorLayers::CORE); }

        void StartSimulation() override {
            subscriptionId = GetEventBus().Subscribe<TransformEvent>(
                [this](const TransformEvent& e) { OnTransformEvent(e); },
                Events::EventDispatchMode::Immediate);
        }

        void BeginFrameSimulation() override {
            if (!transformDomain) return;

            auto& bodies = GetBodyRegistry().GetAllBodies();

            for (auto& body : bodies) {
                auto* feature = body.GetFeatureOfType<TransformFeature>();
                if (!feature) continue;

                feature->position = transformDomain->GetGlobalPosition(body.transformId);
                feature->scale = transformDomain->GetGlobalScale(body.transformId);
                feature->rotation = transformDomain->GetGlobalRotation(body.transformId);
            }
        }

        void EndFrameSimulation() override {
            if (!transformDomain) return;

            auto& bodies = GetBodyRegistry().GetAllBodies();

            for (auto& body : bodies) {
                auto* feature = body.GetFeatureOfType<TransformFeature>();
                if (!feature) continue;
                if (feature->isConst) continue;

                auto it = pending.find(body.GetId());
                if (it != pending.end()) {
                    const auto& e = it->second;
                    feature->position = feature->position + e.changePosition;
                    feature->scale = feature->scale + e.changeScale;
                    feature->rotation = (e.changeRotation * feature->rotation).Normalized();
                    pending.erase(it);
                }

                transformDomain->SetGlobalPositionAsLocal(body.transformId, feature->position);
                transformDomain->SetGlobalScaleAsLocal(body.transformId, feature->scale);
                transformDomain->SetGlobalRotationAsLocal(body.transformId, feature->rotation);
            }

            pending.clear();
        }

        void DestroySimulation() override {
            if (subscriptionId != 0) {
                GetEventBus().Unsubscribe<TransformEvent>(subscriptionId);
                subscriptionId = 0;
            }
            pending.clear();
        }

        void SetTransformDomain(::Transform::TransformDomain3D* domain) { transformDomain = domain; }
    };
}