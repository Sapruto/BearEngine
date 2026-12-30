#pragma once

#include "Domains/Core/DomainSystem.h"

#include "ShapeRegistry.h"
#include "IBroadphase.h"
#include "CollisionDetector.h"
#include "CollisionEventBus.h"

#include "../Broadphases/DynamicBVHBroadphase.h"

#include <memory>
#include <vector>
#include <span>

namespace Collisions {
    class CollisionDomain final : public Domains::IDomainSystem {
    private:
        ShapeRegistry registry;
        std::unique_ptr<IBroadphase> broadphase;
        CollisionDetector detector;
        CollisionEventBus eventBus;

        std::vector<BroadphaseEntry> entries;
        std::vector<ContactData> contacts;

    public:
        explicit CollisionDomain(std::unique_ptr<IBroadphase> customBroadphase = std::make_unique<DynamicBVHBroadphase>())
            : broadphase(std::move(customBroadphase)), eventBus(registry) {}

        void BeginFrameDomain() override {
            entries.clear();
            contacts.clear();

            if (!broadphase) return;

            registry.CollectAllBroadphaseEntries(entries);

            broadphase->Update(entries);
            std::span<const BroadphasePair> candidatePairs = broadphase->ComputePairs();

            for (const auto& pair : candidatePairs) {
                if (auto contact = detector.Detect(pair.a, pair.b)) {
                    contacts.push_back(*contact);
                    eventBus.Report(*contact);
                }
            }

            eventBus.Flush();
        }

        void SetBroadphase(std::unique_ptr<IBroadphase> broadphase_) { broadphase = std::move(broadphase_); }

        ShapeRegistry& GetRegistry() { return registry; }
        const ShapeRegistry& GetRegistry() const { return registry; }

        CollisionDetector& GetDetector() { return detector; }
        const CollisionDetector& GetDetector() const { return detector; }

        CollisionEventBus& GetEventBus() { return eventBus; }
        const CollisionEventBus& GetEventBus() const { return eventBus; }

        std::span<const ContactData> GetContacts() const { return contacts; }
    };
}