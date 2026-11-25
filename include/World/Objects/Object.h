#pragma once

#include "../Models/ModelStorages.h"
#include "../Models/ModelTraits.h"

namespace World::Scene {
    class Scene;
}

namespace World::Objects {
    class Object {
        friend class ObjectStorage;

    private:
        std::size_t storageIndex = 0;
        Models::ObjectModelStorage modelStorage;

    public:
        Object() = default;
        ~Object();

        template<Models::IsObjectModel ModelT, typename... Args>
        ModelT* AddModel(Args&&... args) {
            if (!modelStorage.Emplace<ModelT>(std::forward<Args>(args)...)) {
                return nullptr;
            }

            ModelT* model = modelStorage.Get<ModelT>();
            model->OnAttach(this);

            return model;
        }

        template<Models::IsObjectModel ModelT>
        ModelT* GetModel() noexcept {
            return modelStorage.Get<ModelT>();
        }

        template<Models::IsObjectModel ModelT>
        const ModelT* GetModel() const noexcept {
            return modelStorage.Get<ModelT>();
        }

        template<Models::IsObjectModel ModelT>
        bool HasModel() const noexcept {
            return modelStorage.Get<ModelT>() != nullptr;
        }

        template<Models::IsObjectModel ModelT>
        bool RemoveModel() {
            ModelT* model = modelStorage.Get<ModelT>();
            if (!model) return false;

            model->OnDetach();
            return modelStorage.Remove<ModelT>();
        }
    };
}