#pragma once

#include "World/Data/DataTag.h"
#include "General/TypeGeneration/TypeId.h"
#include "IPhysicFeature.h"
#include "World/Data/Types.h"

#include <atomic>
#include <unordered_map>
#include <memory>
#include <utility>

namespace Physic::Body {
    using BodyId = uint32_t;

    class PhysicalBody : public World::Data::DataTag {
    private:
        std::unordered_map<General::Typing::TypeId, std::unique_ptr<IPhysicFeature>> typeToFeature;
        BodyId id = 0;

        inline static std::atomic<BodyId> nextId{1};

    public:
        World::Data::DataId transformId;

        PhysicalBody() : id(nextId.fetch_add(1)) {}
        ~PhysicalBody() = default;

        PhysicalBody(const PhysicalBody&) = delete;
        PhysicalBody& operator=(const PhysicalBody&) = delete;
        PhysicalBody(PhysicalBody&&) = default;
        PhysicalBody& operator=(PhysicalBody&&) = default;

        template<typename T, typename... Args>
        T* UpsertFeature(Args&&... args) {
            static_assert(std::is_base_of_v<IPhysicFeature, T>,
                            "T must be derived from IPhysicFeature");

            auto feature = std::make_unique<T>(std::forward<Args>(args)...);
            T* ptr = feature.get();

            typeToFeature[General::Typing::GetTypeId<T>()] = std::move(feature);
            return ptr;
        }

        template<typename T>
        bool RemoveFeature() {
            return typeToFeature.erase(General::Typing::GetTypeId<T>()) > 0;
        }

        template<typename T>
        T* GetFeatureOfType() {
            auto it = typeToFeature.find(General::Typing::GetTypeId<T>());
            return it != typeToFeature.end() ? static_cast<T*>(it->second.get()) : nullptr;
        }

        template<typename T>
        const T* GetFeatureOfType() const {
            auto it = typeToFeature.find(General::Typing::GetTypeId<T>());
            return it != typeToFeature.end() ? static_cast<const T*>(it->second.get()) : nullptr;
        }

        template<typename T>
        bool HasFeature() const {
            return typeToFeature.find(General::Typing::GetTypeId<T>()) != typeToFeature.end();
        }

        const std::unordered_map<General::Typing::TypeId, std::unique_ptr<IPhysicFeature>>& GetTypeToFeatures() const { return typeToFeature; }

        BodyId GetId() { return id; }
    };
}