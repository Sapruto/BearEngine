#include "Engine/Serialization_V2/Parsing/Serialization/Serializator.h"
#include "Engine/Serialization_V2/Meta/MetaStorage.h"
#include "Engine/Serialization_V2/Meta/ReflectableContext.h"
#include "Engine/Serialization_V2/Archive/Base/IWriteArchive.h"
#include "Engine/Serialization_V2/Parsing/Keys.h"
#include "World/Topology/TopologyContext.h"

using namespace Serialization::Parsing;

Serializator::Serializator()
    : metaStorage(Meta::GetMetaStorage()) {}

void Serializator::SerializeArea(const World::Topology::MonitoredArea& area, Archive::IWriteArchive& out) {
    const auto& reflectables = Meta::ReflectableContext::Get();
    const auto& nodes = area.GetNodes();

    out.BeginObject(Keys::SCENE);

    out.BeginArray(Keys::TOPOLOGY, nodes.size());
    for (const auto& node : nodes) {
        out.BeginObject();
        out.Write(Keys::NODE_ID, node.id);
        out.Write(Keys::TYPE_ID, node.typeId);
        out.WriteArray(Keys::PARENTS, node.parents);
        out.WriteArray(Keys::CHILDREN, node.childrens);
        out.EndObject();
    }
    out.EndArray();

    out.BeginArray(Keys::OBJECTS);
    for (const auto& node : nodes) {
        const auto* meta = metaStorage.GetDesc(node.typeId);
        if (!meta) continue;

        const auto* instances = reflectables.GetInstances(meta);
        if (!instances || std::ranges::find(*instances, node.instance) == instances->end()) {
            continue;
        }

        out.BeginObject();
        out.Write(Keys::NODE_ID, node.id);
        out.Write(Keys::CLASS_NAME, meta->className);
        SerializeFields(node.instance, *meta, out);
        out.EndObject();
    }
    out.EndArray();

    out.EndObject();
}