#pragma once

#include "General/TypeGeneration/TypeId.h"
#include "ModelsFwd.h"

#include <type_traits>

namespace World::Models {
    struct IModelTypable {
        virtual ~IModelTypable() = default;
        virtual General::Typing::TypeId GetTypeId() const noexcept = 0;
    };

    template<typename BaseInterface, typename IdType>
    class ModelTypable : public BaseInterface {
    public:
        static constexpr General::Typing::TypeId StaticTypeId() noexcept {
            return General::Typing::GetTypeId<IdType>();
        }

        General::Typing::TypeId GetTypeId() const noexcept final {
            return StaticTypeId();
        }
    };

    template<typename T>
    concept IsSceneModel = std::is_base_of_v<ISceneModel, T> && !std::is_same_v<ISceneModel, T>;

    template<typename T>
    concept IsObjectModel = std::is_base_of_v<IObjectModel, T> && !std::is_same_v<IObjectModel, T>;
}