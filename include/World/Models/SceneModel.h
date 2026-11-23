#pragma once

#include "ModelTraits.h"
#include <cassert>

namespace World::Models {
    class IObjectModel;

    class ISceneModel {
    public:
        virtual ~ISceneModel() = default;

        virtual void Awake() {}
        virtual void Start() {}
        virtual void Update() {}
        virtual void Destroy() {}

        virtual void RegisterObject(IObjectModel* model) = 0;
        virtual void UnregisterObject(IObjectModel* model) = 0;

        virtual ModelTypeId GetTypeId() const noexcept = 0;
    };

    template<typename TObjectModel>
    class SceneModelT : public ISceneModel {
        static_assert(IsObjectModel<TObjectModel>,
                        "TObjectModel must derive from IObjectModel");
    protected:
        virtual void OnRegister(TObjectModel& model) = 0;
        virtual void OnUnregister(TObjectModel& model) = 0;

    public:
        using ObjectModelType = TObjectModel;

        void RegisterObject(IObjectModel* model) final {
            assert(model != nullptr);
            OnRegister(*static_cast<TObjectModel*>(model));
        }

        void UnregisterObject(IObjectModel* model) final {
            assert(model != nullptr);
            OnUnregister(*static_cast<TObjectModel*>(model));
        }

        static constexpr ModelTypeId StaticTypeId() noexcept {
            return GetModelTypeId<TObjectModel>();
        }

        ModelTypeId GetTypeId() const noexcept override {
            return StaticTypeId();
        }
    };
}