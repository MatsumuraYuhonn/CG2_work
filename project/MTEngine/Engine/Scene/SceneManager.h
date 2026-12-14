#pragma once

#include <memory>
#include <string>
#include <utility>

#include "MTEngine/Engine/Scene/BaseScene.h"
#include "MTEngine/Engine/Scene/BaseSceneFactory.h"

namespace MTEngine {

    // 現在のゲームシーンを所有し、安全なタイミングで切り替える。
    class SceneManager {
    public:
        void Initialize(BaseSceneFactory* sceneFactory) {
            sceneFactory_ = sceneFactory;
        }

        bool ChangeScene(const std::string& sceneName) {
            if (!sceneFactory_) {
                return false;
            }

            std::unique_ptr<BaseScene> nextScene =
                sceneFactory_->CreateScene(sceneName);
            if (!nextScene) {
                return false;
            }

            nextScene_ = std::move(nextScene);
            return true;
        }

        void Update() {
            ApplyPendingScene();

            if (!currentScene_) {
                return;
            }

            currentScene_->Update();
            ApplyPendingScene();
        }

        void Draw() {
            if (!currentScene_) {
                return;
            }

            currentScene_->Draw();
        }

        void Finalize() {
            nextScene_.reset();

            if (!currentScene_) {
                return;
            }

            currentScene_->Finalize();
            currentScene_.reset();
        }

    private:
        void ApplyPendingScene() {
            if (!nextScene_) {
                return;
            }

            if (currentScene_) {
                currentScene_->Finalize();
            }

            currentScene_ = std::move(nextScene_);
            currentScene_->Initialize();
        }

        std::unique_ptr<BaseScene> currentScene_;
        std::unique_ptr<BaseScene> nextScene_;
        BaseSceneFactory* sceneFactory_ = nullptr;
    };

}
