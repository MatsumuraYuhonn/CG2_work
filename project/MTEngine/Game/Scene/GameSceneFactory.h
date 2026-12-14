#pragma once

#include <memory>
#include <string>
#include <utility>

#include "MTEngine/Engine/Input/Input.h"
#include "MTEngine/Engine/Scene/BaseSceneFactory.h"
#include "MTEngine/Engine/Scene/SceneManager.h"
#include "MTEngine/Game/Scene/GameScene.h"
#include "MTEngine/Game/Scene/SceneNames.h"
#include "MTEngine/Game/Scene/TitleScene.h"

namespace Game {

    // ゲーム固有のシーンと、その生成に必要な依存関係をまとめる。
    class GameSceneFactory final : public MTEngine::BaseSceneFactory {
    public:
        void Initialize(
            MTEngine::Input* input,
            MTEngine::SceneManager* sceneManager,
            GameSceneContext gameSceneContext,
            std::string sceneFilePath,
            std::string particleFilePath) {
            input_ = input;
            sceneManager_ = sceneManager;
            gameSceneContext_ = gameSceneContext;
            sceneFilePath_ = std::move(sceneFilePath);
            particleFilePath_ = std::move(particleFilePath);
        }

        std::unique_ptr<MTEngine::BaseScene> CreateScene(
            const std::string& sceneName) override {
            if (sceneName == SceneNames::kTitle) {
                return std::make_unique<TitleScene>(
                    input_,
                    sceneManager_);
            }

            if (sceneName == SceneNames::kGame) {
                return std::make_unique<GameScene>(
                    gameSceneContext_,
                    sceneFilePath_,
                    particleFilePath_);
            }

            return nullptr;
        }

    private:
        MTEngine::Input* input_ = nullptr;
        MTEngine::SceneManager* sceneManager_ = nullptr;
        GameSceneContext gameSceneContext_;
        std::string sceneFilePath_;
        std::string particleFilePath_;
    };

}
