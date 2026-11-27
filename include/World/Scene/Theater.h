#pragma once

#include "../WorldContext.h"

#include "Scene.h"
#include "Logger/Logger.h"

#include <vector>
#include <memory>

namespace World {
    class WorldLoop;
}

namespace World::Scene {
    class Theater {
    private:
        std::vector<std::unique_ptr<Scene>> scenes;
        Scene* currentScene = nullptr;
        Scene* nextScene = nullptr;

        bool IsReady() const {
            if (scenes.empty()) {
                Logging::LoggerFacade::Error("Theater has no scenes");
                return false;
            }
            return true;
        }

        void SwapToNextScene(WorldContext ctx) {
            if (!nextScene || nextScene == currentScene) {
                nextScene = nullptr;
                return;
            }

            if (currentScene) {
                ctx.domainRoot.OnSceneUnload(*currentScene);
            }

            currentScene = nextScene;
            nextScene = nullptr;

            currentScene->AwakeScene();
            currentScene->StartScene();
            ctx.domainRoot.OnSceneLoad(*currentScene);
        }
        
    public:
        Theater() = default;
        ~Theater() = default;

        void StartTheater(WorldContext ctx) {
            if (!IsReady()) return;

            if (!nextScene && !currentScene) {
                nextScene = scenes.front().get();
            }

            SwapToNextScene(ctx);
        }

        void UpdateTheater(WorldContext ctx) {
            if (!IsReady()) return;

            if (nextScene) {
                SwapToNextScene(ctx);
            }

            if (currentScene) {
                currentScene->UpdateScene();
            }
        }

        void DestroyTheater(WorldContext ctx) {
            if (currentScene) {
                ctx.domainRoot.OnSceneUnload(*currentScene);
                currentScene->DestroyScene();
                currentScene = nullptr;
            }
            nextScene = nullptr;
            scenes.clear();
        }

        Scene* AddScene(std::unique_ptr<Scene> scene) {
            if (!scene) return nullptr;
            Scene* raw = scene.get();
            scenes.push_back(std::move(scene));

            if (!currentScene && !nextScene) {
                nextScene = raw;
            }
            return raw;
        }

        void RemoveScene(Scene* scene) {
            if (!scene) return;
            if (scene == currentScene || scene == nextScene) {
                Logging::LoggerFacade::Warn("Cannot remove active or pending scene");
                return;
            }

            std::erase_if(scenes, [scene](const std::unique_ptr<Scene>& p) {
                return p.get() == scene;
            });
        }

        void ChangeCurrentScene(Scene* scene) {
            if (!scene) return;

            auto it = std::ranges::find_if(scenes,
                [scene](const std::unique_ptr<Scene>& p) { return p.get() == scene; });

            if (it != scenes.end()) {
                nextScene = scene;
            }
            else {
                Logging::LoggerFacade::Warn("Try change to scene not registered in Theater");
            }
        }

        Scene* GetCurrentScene() const noexcept { return currentScene; }
    };
}