#pragma once

#include "../Models/SceneModel.h"
#include "ObjectBehaviourModel.h"

#include <algorithm>
#include <vector>

namespace World::Behaviours {
    class SceneBehaviourModel : public Models::SceneModelT<ObjectBehaviourModel> {
    private:
        std::vector<ObjectBehaviourModel*> behaviours;

        void OnRegister(ObjectBehaviourModel& model) override {
            if (std::find(behaviours.begin(), behaviours.end(), &model) == behaviours.end()) {
                behaviours.push_back(&model);
            }
        }

        void OnUnregister(ObjectBehaviourModel& model) override {
            std::erase(behaviours, &model);
        }

        template<typename Fn>
        void InvokeAll(Fn&& fn) {
            std::size_t i = 0;
            while (i < behaviours.size()) {
                ObjectBehaviourModel* b = behaviours[i];
                if (!b) {
                    behaviours[i] = behaviours.back();
                    behaviours.pop_back();
                    continue;
                }
                fn(*b);
                i++;
            }
        }

    public:
        void OnAwakeScene() override {
            InvokeAll([](ObjectBehaviourModel& b) { b.AwakeBehaviours(); });
        }

        void OnStartScene() override {
            InvokeAll([](ObjectBehaviourModel& b) { b.StartBehaviours(); });
        }

        void OnUpdateScene() override {
            InvokeAll([](ObjectBehaviourModel& b) { b.UpdateBehaviours(); });
        }

        void OnDestroyScene() override {
            for (auto it = behaviours.rbegin(); it != behaviours.rend(); ++it) {
                if (*it) (*it)->DestroyBehaviours();
            }
            behaviours.clear();
        }
    };
}