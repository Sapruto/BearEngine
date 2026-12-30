#pragma once

#include "Domains/Collisions/3D/Core/CollisionDomain.h"
#include "Domains/Physics/Body/PhysicalBody.h"

#include "../../../Core/IPhysicSimulator.h"
#include "../../SimulatorLayers.h"
#include "../../Core/TransformSimulation/TransformFeature.h"
#include "../../Core/MassSimulation/MassFeature.h"
#include "../Kinematics/KinematicFeature.h"
#include "../Kinematics/KinematicEvent.h"
#include "Contact.h"
#include "RestitutionFeature.h"

#include <unordered_map>
#include <vector>
#include <algorithm>

namespace Physic::Mechanics::Contact {
    class ContactSimulator : public IPhysicSimulator {
    private:
        struct Speeds {
            Vector3f speedA = Vector3f::Zero();
            Vector3f speedB = Vector3f::Zero();
            Speeds() = default;
            Speeds(Vector3f a, Vector3f b) : speedA(a), speedB(b) {}
        };

        struct InverseMasses {
            float invMassA = 0.0f;
            float invMassB = 0.0f;
            InverseMasses() = default;
            InverseMasses(float a, float b) : invMassA(a), invMassB(b) {}
        };

        struct DataKeyHash {
            size_t operator()(const World::Data::DataKey& k) const noexcept {
                size_t h1 = std::hash<World::Data::DataId>{}(k.dataId);
                size_t h2 = std::hash<World::Data::PoolId>{}(k.poolId);
                return h1 ^ (h2 + 0x9e3779b9 + (h1 << 6) + (h1 >> 2));
            }
        };

        std::vector<Contact> contacts;
        std::unordered_map<World::Data::DataKey, Body::BodyId, DataKeyHash> shapeToBody;
        Collisions::CollisionDomain* collisionDomain = nullptr;

        const float defaultRestitution = 0.3f;
        const float positionCorrectionPercent = 0.8f;
        const float slop = 0.001f;

        Speeds GetSpeeds(Body::PhysicalBody* a, Body::PhysicalBody* b) {
            auto* ka = a->GetFeatureOfType<Kinematics::KinematicFeature>();
            auto* kb = b->GetFeatureOfType<Kinematics::KinematicFeature>();
            if (!ka || !kb) {
                return Speeds();
            }
            return Speeds(ka->velocity, kb->velocity);
        }

        InverseMasses GetInverseMasses(Body::PhysicalBody* a, Body::PhysicalBody* b) {
            auto* ma = a->GetFeatureOfType<Mass::MassFeature>();
            auto* mb = b->GetFeatureOfType<Mass::MassFeature>();
            float invA = (ma && ma->GetMass() > 0.0f) ? 1.0f / ma->GetMass() : 0.0f;
            float invB = (mb && mb->GetMass() > 0.0f) ? 1.0f / mb->GetMass() : 0.0f;
            return InverseMasses(invA, invB);
        }

        float GetRestitution(Body::PhysicalBody* a, Body::PhysicalBody* b) {
            auto* ra = a->GetFeatureOfType<RestitutionFeature>();
            auto* rb = b->GetFeatureOfType<RestitutionFeature>();
            if (!ra || !rb) {
                return defaultRestitution;
            }
            return (ra->restitution + rb->restitution) * 0.5f;
        }

        Body::PhysicalBody* BodyFromShapeKey(World::Data::DataKey shapeKey) {
            auto it = shapeToBody.find(shapeKey);
            if (it == shapeToBody.end()) {
                return nullptr;
            }
            return GetBodyRegistry().GetBody(it->second);
        }

    public:
        ContactSimulator() { SetLayer(SimulatorLayers::Mechanics::CONTACT); }

        void SetCollisionDomain(Collisions::CollisionDomain* domain) { collisionDomain = domain; }

        void BindShapeToBody(World::Data::DataKey shapeKey, Body::BodyId bodyId) {
            shapeToBody[shapeKey] = bodyId;
        }

        void UnbindShape(World::Data::DataKey shapeKey) {
            shapeToBody.erase(shapeKey);
        }

        void BeginFrameSimulation() override {
            contacts.clear();
            if (!collisionDomain) {
                return;
            }

            const auto raw = collisionDomain->GetContacts();
            contacts.reserve(raw.size());

            for (const auto& info : raw) {
                if (info.pointCount == 0) {
                    continue;
                }

                Body::PhysicalBody* a = BodyFromShapeKey(info.a);
                Body::PhysicalBody* b = BodyFromShapeKey(info.b);
                if (!a || !b || a == b) {
                    continue;
                }

                if (!a->GetFeatureOfType<Mass::MassFeature>() || !b->GetFeatureOfType<Mass::MassFeature>()) {
                    continue;
                }

                float maxDepth = 0.0f;
                Vector3f avgPoint = Vector3f::Zero();

                for (uint8_t i = 0; i < info.pointCount; i++) {
                    maxDepth = std::max(maxDepth, info.points[i].penetaration);
                    avgPoint += (info.points[i].worldPointA + info.points[i].worldPointB) * 0.5f;
                }

                if (maxDepth <= 0.0f) {
                    continue;
                }

                avgPoint = avgPoint * (1.0f / static_cast<float>(info.pointCount));

                Contact c;
                c.a = a->GetId();
                c.b = b->GetId();
                c.point = avgPoint;
                c.normal = info.normal;
                c.penetration = maxDepth;
                contacts.push_back(c);
            }
        }

        void EndFrameSimulation() override {
            auto& eventBus = GetEventBus();
            auto& bodyRegistry = GetBodyRegistry();

            for (auto& contact : contacts) {
                auto* a = bodyRegistry.GetBody(contact.a);
                auto* b = bodyRegistry.GetBody(contact.b);
                if (!a || !b) {
                    continue;
                }

                const auto inv = GetInverseMasses(a, b);
                const float invSum = inv.invMassA + inv.invMassB;
                if (invSum <= 1e-8f) {
                    continue;
                }

                const auto speeds = GetSpeeds(a, b);
                const Vector3f relativeSpeed = speeds.speedB - speeds.speedA;
                const float normalSpeed = relativeSpeed.Dot(contact.normal);

                const float correction = std::max(contact.penetration - slop, 0.0f)
                                       * positionCorrectionPercent / invSum;
                const Vector3f correctionVec = contact.normal * correction;

                if (auto* ta = a->GetFeatureOfType<Physic::Transform::TransformFeature>()) {
                    ta->position -= correctionVec * inv.invMassA;
                }
                if (auto* tb = b->GetFeatureOfType<Physic::Transform::TransformFeature>()) {
                    tb->position += correctionVec * inv.invMassB;
                }

                if (normalSpeed > 0.0f) {
                    continue;
                }

                const float restitution = GetRestitution(a, b);
                float normalImpulse = -(1.0f + restitution) * normalSpeed / invSum;
                if (normalImpulse < 0.0f) {
                    normalImpulse = 0.0f;
                }

                eventBus.AddEvent(std::make_unique<Kinematics::ImpulseEvent>(
                    contact.a, -(normalImpulse * inv.invMassA * contact.normal)));
                eventBus.AddEvent(std::make_unique<Kinematics::ImpulseEvent>(
                    contact.b, (normalImpulse * inv.invMassB * contact.normal)));
            }
        }
    };
}