#pragma once

#include "Engine/Serialization_V2/Meta/Reflect/Reflectable.h"
#include "Engine/Serialization_V2/Meta/Reflect/ReflectableConcept.h"
#include "Systems/Resource/ResourceRef.h"
#include "../Materials/Material.h"
#include "Mesh.h"
#include "World/Data/DataTag.h"
#include "World/Data/Types.h"

#include <string>
#include <vector>
#include <memory>

namespace Renderer::R3D {
    struct Renderable3D : public World::Data::DataTag, public Serialization::Meta::ReflectableT<Renderable3D> {
        World::Data::DataKey transformKey{};
        std::string meshPath;
        std::vector<std::unique_ptr<Materials::Material>> materials;

        Resources::ResourceRef<Mesh> mesh;

        static void Reflect(Serialization::Meta::ReflectTag, Serialization::Meta::MetaClass<Renderable3D>& desc) {
            desc.SetName("Renderable3D")
                .AddField(&Renderable3D::meshPath, "meshPath")
                .AddField(&Renderable3D::materials, "materials");
        }
    };
}