#pragma once

#include "ModelTraits.h"
#include "ModelsFwd.h"
#include "ObjectModel.h"
#include <cassert>

namespace World::Models {
    class IObjectModel;

    class ISceneModel : public IModelTypable {
    public:
        virtual ~ISceneModel() = default;

        virtual void OnAwakeScene() {}
        virtual void OnStartScene() {}
        virtual void OnUpdateScene() {}
        virtual void OnDestroyScene() {}

        virtual void RegisterObject(IObjectModel* model) = 0;
        virtual void UnregisterObject(IObjectModel* model) = 0;
    };

    template<typename TObjectModel>
    class SceneModelT : public ModelTypable<ISceneModel, TObjectModel> {
        static_assert(IsObjectModel<TObjectModel>,
                        "TObjectModel must derive from IObjectModel");
    protected:
        virtual void OnRegister([[maybe_unused]] TObjectModel& model) {}
        virtual void OnUnregister([[maybe_unused]] TObjectModel& model) {}

    public:
        using ObjectModelType = TObjectModel;

        void RegisterObject(IObjectModel* model) final {
            assert(model != nullptr);
            assert(model->GetTypeId() == TObjectModel::StaticTypeId() && "Wrong object model type for this scene model");
            OnRegister(*static_cast<TObjectModel*>(model));
        }

        void UnregisterObject(IObjectModel* model) final {
            assert(model != nullptr);
            assert(model->GetTypeId() == TObjectModel::StaticTypeId() && "Wrong object model type for this scene model");
            OnUnregister(*static_cast<TObjectModel*>(model));
        }
    };
}