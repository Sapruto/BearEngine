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
        void Awake() override {
            InvokeAll([](ObjectBehaviourModel& b) { b.Awake(); });
        }

        void Start() override {
            InvokeAll([](ObjectBehaviourModel& b) { b.Start(); });
        }

        void Update() override {
            InvokeAll([](ObjectBehaviourModel& b) { b.Update(); });
        }

        void Destroy() override {
            for (auto it = behaviours.rbegin(); it != behaviours.rend(); ++it) {
                if (*it) (*it)->Destroy();
            }
            behaviours.clear();
        }
    };
}