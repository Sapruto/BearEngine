#pragma once

#include "../Models/ModelStorages.h"
#include "../Models/ObjectModel.h"
#include "../Models/ModelTraits.h"
#include "../Signal.h"

namespace World::Scene {
    class Scene;
}

namespace World::Objects {
    enum class ModelEvent {
        ADD_MODEL,
        REMOVE_MODEL
    };

    class Object {
    public:
        using ModelActionSignal = Signals::SingleSignal<Object*, Models::IObjectModel*, ModelEvent>;

    private:
        std::size_t storageIndex = 0;
        Models::ObjectModelStorage modelStorage;

        ModelActionSignal signal;

    public:
        Object() = default;
        ~Object() = default;

        template<Models::IsObjectModel ModelT, typename... Args>
        ModelT* AddModel(Args&&... args) {
            if (!modelStorage.Emplace<ModelT>(std::forward<Args>(args)...)) {
                return nullptr;
            }


            ModelT* model = modelStorage.Get<ModelT>();
            
            model->OnAttach(this);

            signal.Emit(this, model, ModelEvent::ADD_MODEL);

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

            signal.Emit(this, model, ModelEvent::REMOVE_MODEL);

            model->OnDetach();

            return modelStorage.Remove<ModelT>();
        }

        ModelActionSignal& GetSignal() { return signal; }

        void SetStorageIndex(std::size_t storageIndex_) { storageIndex = storageIndex_; }
        std::size_t GetStorageIndex() { return storageIndex; }
    };
}