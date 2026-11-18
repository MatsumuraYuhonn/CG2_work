#include <chrono>
#include <memory>

#include "MTEngine/Engine/Base/Engine.h"
#include "MTEngine/Engine/Scene/SceneSerializer.h"
#include "MTEngine/Engine/Scene/Scene.h"
#include "ClearScene.h"
#include "GameCamera.h"
#include "GameOverScene.h"
#include "GameScene.h"
#include "Player.h"
#include "PlayerBulletManager.h"
#include "TitleScnene.h"

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#endif

namespace {

    enum class SceneType {
        Title,
        Game,
        Clear,
        GameOver
    };

    class GameApplication final : public MTEngine::Engine {
    protected:
        void OnInitialize() override {
            titleScene_.Initialize(*GetInput());
            clearScene_.Initialize(*GetInput());
            gameOverScene_.Initialize(*GetInput());
            ChangeToTitle();

            GetEditor()->RegisterGameObject(
                "Scene Controller",
                [this]() {
                    DrawSceneSelector();
                });

            GetEditor()->RegisterGameObject(
                "Game Camera",
                [this]() {
                    gameCamera_.DrawInspector();
                });

            previousFrameTime_ = Clock::now();
        }

        void OnUpdate() override {
            const Clock::time_point currentTime = Clock::now();
            const std::chrono::duration<float> elapsed =
                currentTime - previousFrameTime_;
            previousFrameTime_ = currentTime;

            const float deltaTime = elapsed.count();

            switch (currentScene_) {
            case SceneType::Title:
                if (titleScene_.Update()) {
                    ChangeToGame();
                }
                break;

            case SceneType::Game:
                UpdateGameScene(deltaTime);
                break;

            case SceneType::Clear:
                if (clearScene_.Update()) {
                    ChangeToTitle();
                }
                break;

            case SceneType::GameOver:
                if (gameOverScene_.Update()) {
                    ChangeToTitle();
                }
                break;
            }

            DrawSceneInterface();
        }

        void OnFinalize() override {
            playerBulletManager_.Clear();
        }

    private:
        void DrawSceneInterface() const {
            switch (currentScene_) {
            case SceneType::Title:
                titleScene_.Draw();
                break;

            case SceneType::Game:
                break;

            case SceneType::Clear:
                clearScene_.Draw();
                break;

            case SceneType::GameOver:
                gameOverScene_.Draw();
                break;
            }
        }

        void UpdateGameScene(float deltaTime) {
            if (GetInput()->TriggerKey(DIK_F11)) {
                if (isGameCameraActive_) {
                    SetActiveCamera(GetDebugCamera());
                    isGameCameraActive_ = false;
                } else {
                    SetActiveCamera(gameCamera_);
                    isGameCameraActive_ = true;
                }
            }

            const GameSceneResult result =
                gameScene_.Update(deltaTime);

            if (result == GameSceneResult::Cleared) {
                ChangeToClear();
            } else if (result == GameSceneResult::GameOver) {
                ChangeToGameOver();
            }
        }

        void DrawSceneSelector() {
#ifdef USE_IMGUI
            ImGui::Text("Scene Controller");
            ImGui::Separator();
            ImGui::TextDisabled(
                "Select a scene to force a debug transition.");

            int selectedScene =
                static_cast<int>(currentScene_);
            const char* sceneNames[] = {
                "Title",
                "Game",
                "Clear",
                "GameOver"
            };

            if (!ImGui::Combo(
                "Current Scene",
                &selectedScene,
                sceneNames,
                IM_ARRAYSIZE(sceneNames))) {
                return;
            }

            const SceneType nextScene =
                static_cast<SceneType>(selectedScene);

            switch (nextScene) {
            case SceneType::Title:
                ChangeToTitle();
                break;

            case SceneType::Game:
                ChangeToGame();
                break;

            case SceneType::Clear:
                ChangeToClear();
                break;

            case SceneType::GameOver:
                ChangeToGameOver();
                break;
            }
#endif
        }

        void ChangeToTitle() {
            playerBulletManager_.Clear();
            GetScene().Clear();
            SetActiveCamera(GetDebugCamera());
            isGameCameraActive_ = false;
            currentScene_ = SceneType::Title;
        }

        void ChangeToGame() {
            playerBulletManager_.Clear();

            const bool isSceneLoaded =
                MTEngine::SceneSerializer::Load(
                    kSceneFilePath,
                    GetScene());

            if (!isSceneLoaded) {
                ChangeToTitle();
                return;
            }

            const bool isGameSceneInitialized =
                gameScene_.Initialize(
                    GetScene(),
                    *GetInput(),
                    player_,
                    playerBulletManager_,
                    gameCamera_);

            if (!isGameSceneInitialized) {
                ChangeToTitle();
                return;
            }

            SetActiveCamera(gameCamera_);
            isGameCameraActive_ = true;
            currentScene_ = SceneType::Game;
        }

        void ChangeToClear() {
            playerBulletManager_.Clear();
            currentScene_ = SceneType::Clear;
        }

        void ChangeToGameOver() {
            playerBulletManager_.Clear();
            currentScene_ = SceneType::GameOver;
        }

        static constexpr const char* kSceneFilePath =
            "MTEngine/Assets/Scenes/main.scene.json";

        using Clock = std::chrono::steady_clock;

        Player player_;
        PlayerBulletManager playerBulletManager_;
        GameCamera gameCamera_;
        TitleScnene titleScene_;
        GameScene gameScene_;
        ClearScene clearScene_;
        GameOverScene gameOverScene_;
        Clock::time_point previousFrameTime_{};
        SceneType currentScene_ = SceneType::Title;
        bool isGameCameraActive_ = false;

    };
}

int WINAPI WinMain(
    _In_ HINSTANCE,
    _In_opt_ HINSTANCE,
    _In_ LPSTR,
    _In_ int) {

    auto game = std::make_unique<GameApplication>();

    game->Initialize();
    game->Run();
    game->Finalize();

    return 0;
}
