#include "Engine/Serialization_V2/Parsing/Serialization/Serializator.h"
#include "Engine/Serialization_V2/Meta/Classes/IClass.h"
#include "Engine/Serialization_V2/Meta/MetaStorage.h"
#include "Engine/Serialization_V2/Meta/Reflect/ReflectableContext.h"
#include "Engine/Serialization_V2/Archive/Base/IWriteArchive.h"
#include "Engine/Serialization_V2/Parsing/Keys.h"
#include "Engine/Serialization_V2/Parsing/Translation/TranslationContext.h"
#include "World/Topology/MonitoredArea.h"

using namespace Serialization::Parsing;

Serializator::Serializator()
    : metaStorage(Meta::GetMetaStorage()) {}

void Serializator::SerializeFields(void* instance, const Meta::IMetaClass& meta, Archive::IWriteArchive& out) {
    FieldTranslator& translator = TranslationContext::GetFieldTranslator();

    out.BeginObject(Keys::FIELDS);
    for (const auto& field : meta.GetFields()) {
        translator.WriteField(instance, *field, out);
    }
    out.EndObject();
}

void Serializator::SerializeArea(const World::Topology::MonitoredArea& area, Archive::IWriteArchive& out) {
    const auto& reflectables = Meta::ReflectableContext::Get();
    const auto& nodes = area.GetNodes();

    struct ReflectableEntry {
        const World::Topology::TopologyNode* node;
        const Meta::IMetaClass* meta;
    };

    std::vector<ReflectableEntry> validObjects;
    validObjects.reserve(nodes.size());

    for (const auto& node : nodes) {
        const auto* meta = metaStorage.GetDesc(node.typeId);
        if (!meta) continue;

        const auto* instances = reflectables.GetInstances(meta);
        if (!instances || std::ranges::find(*instances, node.instance) == instances->end()) {
            continue;
        }

        validObjects.push_back({&node, meta});
    }

    out.BeginObject(Keys::WORLD_STATE);

    out.BeginArray(Keys::TOPOLOGY, nodes.size());
    for (const auto& node : nodes) {
        out.BeginObject(Keys::OBJECT);
        out.WriteUInt64(Keys::NODE_ID, node.id);
        out.WriteUInt64(Keys::TYPE_ID, node.typeId);

        out.BeginArray(Keys::PARENTS, node.parents.size());
        for (const auto& p : node.parents) {
            out.WriteUInt64(Keys::PARENT, p);
        }
        out.EndArray();

        out.BeginArray(Keys::CHILDREN, node.childrens.size());
        for (const auto& c : node.childrens) {
            out.WriteUInt64(Keys::CHILD, c);
        }
        out.EndArray();

        out.EndObject();
    }
    out.EndArray();

    out.BeginArray(Keys::OBJECTS, validObjects.size());
    for (const auto& [node, meta] : validObjects) {
        out.BeginObject(Keys::OBJECT);
        out.WriteUInt64(Keys::NODE_ID, node->id);
        out.WriteString(Keys::CLASS_NAME, meta->GetClassName());
        SerializeFields(node->instance, *meta, out);
        out.EndObject();
    }
    out.EndArray();

    out.EndObject();
}