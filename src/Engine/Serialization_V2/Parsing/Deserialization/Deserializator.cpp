#include "Engine/Serialization_V2/Parsing/Deserialization/Deserializator.h"
#include "Engine/Serialization_V2/Meta/Classes/IClass.h"
#include "Engine/Serialization_V2/Parsing/Keys.h"
#include "Engine/Serialization_V2/Parsing/Translation/ClassTranslator.h"
#include "Engine/Serialization_V2/Parsing/Translation/FieldTranslator.h"
#include "Engine/Serialization_V2/Parsing/Translation/TranslationContext.h"

#include <unordered_map>
#include <vector>

using namespace Serialization::Parsing;

void Deserializator::DeserializeFields(void* instance, const Meta::IMetaClass& meta, Archive::IReadArchive& in) {
    FieldTranslator& fieldTranslator = TranslationContext::GetFieldTranslator();

    if (in.BeginObject(Keys::FIELDS)) {
        for (const auto& field : meta.GetFields()) {
            fieldTranslator.ReadField(instance, *field, in);
        }
        in.EndObject();
    }
}

void Deserializator::DeserializeArea(World::Topology::MonitoredArea& targetArea, Archive::IReadArchive& in) {
    ClassTranslator& classTranslator = TranslationContext::GetClassTranslator();

    if (!in.BeginObject(Keys::WORLD_STATE)) {
        return;
    }

    struct SavedNode {
        World::Topology::NodeId oldId = World::Topology::InvalidNodeId;
        General::Typing::TypeId typeId = 0;
        std::vector<World::Topology::NodeId> oldParents;
        std::vector<World::Topology::NodeId> oldChildren;
    };

    std::vector<SavedNode> savedTopology;
    std::unordered_map<World::Topology::NodeId, General::Typing::TypeId> oldIdToType;

    std::size_t topologyCount = 0;
    if (in.BeginArray(Keys::TOPOLOGY, topologyCount)) {
        savedTopology.reserve(topologyCount);

        for (std::size_t i = 0; i < topologyCount; ++i) {
            if (!in.BeginObject(Keys::OBJECT)) continue;

            SavedNode node;
            in.ReadUInt64(Keys::NODE_ID, node.oldId);
            in.ReadUInt64(Keys::TYPE_ID, node.typeId);

            std::size_t parentsCount = 0;
            if (in.BeginArray(Keys::PARENTS, parentsCount)) {
                node.oldParents.reserve(parentsCount);
                for (std::size_t p = 0; p < parentsCount; ++p) {
                    World::Topology::NodeId parentId = World::Topology::InvalidNodeId;
                    if (in.ReadUInt64(Keys::PARENT, parentId)) {
                        node.oldParents.push_back(parentId);
                    }
                }
                in.EndArray();
            }

            std::size_t childrenCount = 0;
            if (in.BeginArray(Keys::CHILDREN, childrenCount)) {
                node.oldChildren.reserve(childrenCount);
                for (std::size_t c = 0; c < childrenCount; ++c) {
                    World::Topology::NodeId childId = World::Topology::InvalidNodeId;
                    if (in.ReadUInt64(Keys::CHILD, childId)) {
                        node.oldChildren.push_back(childId);
                    }
                }
                in.EndArray();
            }

            oldIdToType[node.oldId] = node.typeId;
            savedTopology.push_back(std::move(node));
            in.EndObject();
        }
        in.EndArray();
    }

    std::unordered_map<World::Topology::NodeId, void*> oldIdToInstance;

    std::size_t objectsCount = 0;
    if (in.BeginArray(Keys::OBJECTS, objectsCount)) {
        for (std::size_t i = 0; i < objectsCount; ++i) {
            if (!in.BeginObject(Keys::OBJECT)) continue;

            World::Topology::NodeId oldId = World::Topology::InvalidNodeId;
            in.ReadUInt64(Keys::NODE_ID, oldId);

            std::string className;
            in.ReadString(Keys::CLASS_NAME, className);

            auto typeIt = oldIdToType.find(oldId);
            if (typeIt != oldIdToType.end()) {
                General::Typing::TypeId typeId = typeIt->second;
                const auto* meta = metaStorage.GetDesc(typeId);
                void* instance = classTranslator.Create(typeId);

                if (instance) {
                    oldIdToInstance[oldId] = instance;

                    if (meta) {
                        DeserializeFields(instance, *meta, in);
                    }
                }
            }

            in.EndObject();
        }
        in.EndArray();
    }

    std::vector<World::Topology::NodeId> existingIds;
    existingIds.reserve(targetArea.GetNodes().size());
    for (const auto& existing : targetArea.GetNodes()) {
        existingIds.push_back(existing.id);
    }
    for (World::Topology::NodeId existingId : existingIds) {
        targetArea.UnregisterNode(existingId);
    }

    std::unordered_map<World::Topology::NodeId, World::Topology::NodeId> oldToNewId;
    oldToNewId.reserve(savedTopology.size());

    for (const auto& node : savedTopology) {
        auto instanceIt = oldIdToInstance.find(node.oldId);
        if (instanceIt == oldIdToInstance.end()) continue;

        const World::Topology::NodeId newId = targetArea.RegisterNode(node.typeId, instanceIt->second);
        oldToNewId[node.oldId] = newId;
    }

    for (const auto& node : savedTopology) {
        auto nodeNewIt = oldToNewId.find(node.oldId);
        if (nodeNewIt == oldToNewId.end()) continue;

        for (World::Topology::NodeId oldParentId : node.oldParents) {
            if (auto parentNewIt = oldToNewId.find(oldParentId); parentNewIt != oldToNewId.end()) {
                targetArea.Link(parentNewIt->second, nodeNewIt->second);
            }
        }

        for (World::Topology::NodeId oldChildId : node.oldChildren) {
            if (auto childNewIt = oldToNewId.find(oldChildId); childNewIt != oldToNewId.end()) {
                targetArea.Link(nodeNewIt->second, childNewIt->second);
            }
        }
    }

    for (const auto& node : savedTopology) {
        auto instanceIt = oldIdToInstance.find(node.oldId);
        if (instanceIt == oldIdToInstance.end()) continue;

        std::vector<void*> parents;
        parents.reserve(node.oldParents.size());
        for (World::Topology::NodeId oldParentId : node.oldParents) {
            if (auto pit = oldIdToInstance.find(oldParentId); pit != oldIdToInstance.end()) {
                parents.push_back(pit->second);
            }
        }

        classTranslator.Attach(node.typeId, instanceIt->second, parents);
    }

    in.EndObject();
}