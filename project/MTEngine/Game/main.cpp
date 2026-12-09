#include <algorithm>
#include <chrono>
#include <memory>
#include <vector>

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
        Tutorial,
        Game,
        Clear,
        GameOver
    };

    class GameApplication final : public MTEngine::Engine {
    protected:
        void OnInitialize() override {
            GetAudioManager()->LoadWave(kTitleBgmFilePath);
            GetAudioManager()->LoadWave(kTutorialBgmFilePath);
            GetAudioManager()->LoadWave(kBattleBgmFilePath);
            GetAudioManager()->LoadWave(kClearBgmFilePath);
            GetAudioManager()->LoadWave(kGameOverBgmFilePath);
            GetAudioManager()->LoadWave(kDamageSeFilePath);
            GetAudioManager()->LoadWave(kFiringSeFilePath);
            GetAudioManager()->LoadWave(kDashSeFilePath);
            GetAudioManager()->LoadWave(kChargeSeFilePath);
            GetAudioManager()->LoadWave(kMeteoriteSeFilePath);

            titleScene_.Initialize(
                *GetInput(),
                *GetRenderer());
            clearScene_.Initialize(*GetInput(), *GetRenderer());
            gameOverScene_.Initialize(*GetInput(), *GetRenderer());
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

            RemoveFinishedSoundEffects();

            switch (currentScene_) {
            case SceneType::Title:
                if (titleScene_.Update()) {
                    ChangeToTutorial();
                }
                break;

            case SceneType::Tutorial:
                UpdateTutorialScene(deltaTime);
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

            PlayPendingSoundEffects();
            UpdateChargeSoundEffect();

            DrawSceneInterface();
        }

        void OnFinalize() override {
            playerBulletManager_.Clear();
            chargeSoundEffect_.reset();
            soundEffects_.clear();
            currentBgm_.reset();
        }

        void OnDraw() override {
            if (currentScene_ == SceneType::Title) {
                titleScene_.Draw();
            } else if (currentScene_ == SceneType::Tutorial) {
                gameScene_.DrawTutorialLockOnReticle(
                    GetActiveCamera(),
                    tutorialTargetId_,
                    kTutorialTargetRadius);
                gameScene_.DrawUltimateChargeUI();
                gameScene_.DrawPlayerHealthUI();
                gameScene_.DrawTutorialGuideUI();
            } else if (currentScene_ == SceneType::Game) {
                gameScene_.DrawLockOnReticle(GetActiveCamera());
                gameScene_.DrawBossHealthUI();
                gameScene_.DrawUltimateChargeUI();
                gameScene_.DrawPlayerHealthUI();
            } else if (currentScene_ == SceneType::Clear) {
                clearScene_.Draw();
            } else if (currentScene_ == SceneType::GameOver) {
                gameOverScene_.Draw();
            }
        }

    private:
        void DrawSceneInterface() const {
            switch (currentScene_) {
            case SceneType::Title:
                break;

            case SceneType::Tutorial:
                break;

            case SceneType::Game:
                break;

            case SceneType::Clear:
                break;

            case SceneType::GameOver:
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

        void UpdateTutorialScene(float deltaTime) {
            if (GetInput()->TriggerKey(DIK_SPACE)) {
                ChangeToGame();
                return;
            }

            player_.Update(deltaTime);
            MTEngine::SceneObject* playerObject =
                player_.GetSceneObject();

            if (!playerObject) {
                ChangeToTitle();
                return;
            }

            const MTEngine::Vector3 playerPosition =
                playerObject->transform.translate;
            gameCamera_.Update(
                *GetInput(),
                playerPosition,
                deltaTime);
            gameScene_.UpdateTutorialUI(deltaTime);

            UpdateTutorialTargetSelection(playerPosition);
            const MTEngine::SceneObject* targetObject =
                GetScene().FindObject(tutorialTargetId_);
            std::vector<PlayerAttackTarget> attackTargets;

            for (uint64_t targetId : tutorialTargetIds_) {
                const MTEngine::SceneObject* targetObject =
                    GetScene().FindObject(targetId);

                if (!targetObject) {
                    continue;
                }

                PlayerAttackTarget attackTarget;
                attackTarget.objectId = targetId;
                attackTarget.position =
                    targetObject->transform.translate;
                attackTarget.radius = kTutorialTargetRadius;
                attackTargets.push_back(attackTarget);
            }

            if (!targetObject) {
                return;
            }

            player_.FaceTarget(targetObject->transform.translate);

            if (GetInput()->TriggerKey(DIK_UP)) {
                playerBulletManager_.TryActivateUltimate();
            }

            playerBulletManager_.Update(
                deltaTime,
                playerPosition,
                targetObject->transform.translate,
                attackTargets);
        }

        void UpdateTutorialTargetSelection(
            const MTEngine::Vector3& playerPosition) {

            std::vector<uint64_t> targetIds =
                GetTutorialTargetsSortedByDistance(playerPosition);

            if (targetIds.empty()) {
                tutorialTargetId_ = 0;
                tutorialNearestTargetIdAtLastInput_ = 0;
                return;
            }

            auto currentTarget = std::find(
                targetIds.begin(),
                targetIds.end(),
                tutorialTargetId_);

            if (currentTarget == targetIds.end()) {
                tutorialTargetId_ = targetIds.front();
                currentTarget = targetIds.begin();
            }

            const bool isRightTriggered =
                GetInput()->TriggerKey(DIK_RIGHT);
            const bool isLeftTriggered =
                GetInput()->TriggerKey(DIK_LEFT);

            if (!isRightTriggered && !isLeftTriggered) {
                return;
            }

            const uint64_t nearestTargetId = targetIds.front();

            if (nearestTargetId !=
                tutorialNearestTargetIdAtLastInput_) {
                tutorialTargetId_ = nearestTargetId;
                tutorialNearestTargetIdAtLastInput_ =
                    nearestTargetId;
                return;
            }

            tutorialNearestTargetIdAtLastInput_ = nearestTargetId;

            if (isRightTriggered) {
                ++currentTarget;

                if (currentTarget == targetIds.end()) {
                    currentTarget = targetIds.begin();
                }

                tutorialTargetId_ = *currentTarget;
                return;
            }

            if (currentTarget == targetIds.begin()) {
                if (targetIds.size() > 1) {
                    ++currentTarget;
                    tutorialTargetId_ = *currentTarget;
                }

                return;
            }

            --currentTarget;
            tutorialTargetId_ = *currentTarget;
        }

        std::vector<uint64_t> GetTutorialTargetsSortedByDistance(
            const MTEngine::Vector3& referencePosition) {

            std::vector<uint64_t> targetIds;

            for (uint64_t targetId : tutorialTargetIds_) {
                if (GetScene().FindObject(targetId)) {
                    targetIds.push_back(targetId);
                }
            }

            std::sort(
                targetIds.begin(),
                targetIds.end(),
                [this, &referencePosition](
                    uint64_t leftId,
                    uint64_t rightId) {
                    const MTEngine::SceneObject* leftObject =
                        GetScene().FindObject(leftId);
                    const MTEngine::SceneObject* rightObject =
                        GetScene().FindObject(rightId);

                    if (!leftObject) {
                        return false;
                    }

                    if (!rightObject) {
                        return true;
                    }

                    const float leftDifferenceX =
                        leftObject->transform.translate.x -
                        referencePosition.x;
                    const float leftDifferenceZ =
                        leftObject->transform.translate.z -
                        referencePosition.z;
                    const float rightDifferenceX =
                        rightObject->transform.translate.x -
                        referencePosition.x;
                    const float rightDifferenceZ =
                        rightObject->transform.translate.z -
                        referencePosition.z;
                    const float leftDistanceSquared =
                        leftDifferenceX * leftDifferenceX +
                        leftDifferenceZ * leftDifferenceZ;
                    const float rightDistanceSquared =
                        rightDifferenceX * rightDifferenceX +
                        rightDifferenceZ * rightDifferenceZ;

                    if (leftDistanceSquared ==
                        rightDistanceSquared) {
                        return leftId < rightId;
                    }

                    return leftDistanceSquared <
                        rightDistanceSquared;
                });

            return targetIds;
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
                "Tutorial",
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

            case SceneType::Tutorial:
                ChangeToTutorial();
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
            PlayBgm(kTitleBgmFilePath);
        }

        void ChangeToTutorial() {
            playerBulletManager_.Clear();
            GetScene().Clear();

            const bool isSceneLoaded =
                MTEngine::SceneSerializer::Load(
                    kTutorialSceneFilePath,
                    GetScene());

            if (!isSceneLoaded) {
                ChangeToTitle();
                return;
            }

            const bool isPlayerInitialized =
                player_.Initialize(GetScene(), *GetInput());
            const bool isBulletManagerInitialized =
                playerBulletManager_.Initialize(GetScene());
            const bool isTutorialUIInitialized =
                gameScene_.InitializeTutorialUI(
                    GetScene(),
                    player_,
                    playerBulletManager_,
                    *GetRenderer());

            tutorialTargetIds_.clear();
            tutorialTargetId_ = 0;
            tutorialNearestTargetIdAtLastInput_ = 0;
            for (const MTEngine::SceneObject& object :
                 GetScene().GetObjects()) {
                if (object.name == "TutorialEnemy") {
                    tutorialTargetIds_.push_back(object.id);
                }
            }

            if (!isPlayerInitialized ||
                !isBulletManagerInitialized ||
                !isTutorialUIInitialized ||
                tutorialTargetIds_.size() != 2) {
                ChangeToTitle();
                return;
            }

            gameCamera_.Initialize(*GetInput());
            SetActiveCamera(gameCamera_);
            isGameCameraActive_ = true;
            currentScene_ = SceneType::Tutorial;
            PlayBgm(kTutorialBgmFilePath);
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
                    gameCamera_,
                    *GetRenderer());

            if (!isGameSceneInitialized) {
                ChangeToTitle();
                return;
            }

            SetActiveCamera(gameCamera_);
            isGameCameraActive_ = true;
            currentScene_ = SceneType::Game;
            PlayBgm(kBattleBgmFilePath);
        }

        void ChangeToClear() {
            playerBulletManager_.Clear();
            currentScene_ = SceneType::Clear;
            PlayBgm(kClearBgmFilePath);
        }

        void ChangeToGameOver() {
            playerBulletManager_.Clear();
            currentScene_ = SceneType::GameOver;
            PlayBgm(kGameOverBgmFilePath);
        }

        void PlayBgm(const char* filePath) {
            currentBgm_.reset();
            currentBgm_ = GetAudioManager()->Play(
                filePath,
                true,
                kBgmVolume);
        }

        void PlayPendingSoundEffects() {
            if (player_.ConsumeDamageTaken()) {
                PlaySoundEffect(
                    kDamageSeFilePath,
                    kSoundEffectVolume);
            }

            if (gameScene_.ConsumeBossProjectileFired()) {
                PlaySoundEffect(
                    kFiringSeFilePath,
                    kSoundEffectVolume);
            }

            if (player_.ConsumeDodgeStarted()) {
                PlaySoundEffect(
                    kDashSeFilePath,
                    kSoundEffectVolume);
            }

            if (gameScene_.ConsumeMeteorImpacted()) {
                PlaySoundEffect(
                    kMeteoriteSeFilePath,
                    kMeteoriteSoundEffectVolume);
            }
        }

        void UpdateChargeSoundEffect() {
            const bool shouldPlay =
                currentScene_ == SceneType::Game &&
                gameScene_.IsBossCharging();

            if (shouldPlay) {
                if (!chargeSoundEffect_) {
                    chargeSoundEffect_ = GetAudioManager()->Play(
                        kChargeSeFilePath,
                        true,
                        kSoundEffectVolume);
                }

                return;
            }

            chargeSoundEffect_.reset();
        }

        void PlaySoundEffect(
            const char* filePath,
            float volume) {

            soundEffects_.push_back(
                GetAudioManager()->Play(
                    filePath,
                    false,
                    volume));
        }

        void RemoveFinishedSoundEffects() {
            auto iterator = soundEffects_.begin();

            while (iterator != soundEffects_.end()) {
                if (!(*iterator)->IsPlaying()) {
                    iterator = soundEffects_.erase(iterator);
                    continue;
                }

                ++iterator;
            }
        }

        static constexpr const char* kSceneFilePath =
            "MTEngine/Assets/Scenes/main.scene.json";
        static constexpr const char* kTutorialSceneFilePath =
            "MTEngine/Assets/Scenes/tutorial.scene.json";
        static constexpr const char* kTitleBgmFilePath =
            "MTEngine/Assets/Resources/BGM/title.mp3";
        static constexpr const char* kTutorialBgmFilePath =
            "MTEngine/Assets/Resources/BGM/tutorial.mp3";
        static constexpr const char* kBattleBgmFilePath =
            "MTEngine/Assets/Resources/BGM/battle.mp3";
        static constexpr const char* kClearBgmFilePath =
            "MTEngine/Assets/Resources/BGM/GameClear.mp3";
        static constexpr const char* kGameOverBgmFilePath =
            "MTEngine/Assets/Resources/BGM/gameover.mp3";
        static constexpr const char* kDamageSeFilePath =
            "MTEngine/Assets/Resources/SE/damege.mp3";
        static constexpr const char* kFiringSeFilePath =
            "MTEngine/Assets/Resources/SE/firing.mp3";
        static constexpr const char* kDashSeFilePath =
            "MTEngine/Assets/Resources/SE/dash.mp3";
        static constexpr const char* kChargeSeFilePath =
            "MTEngine/Assets/Resources/SE/Charge.mp3";
        static constexpr const char* kMeteoriteSeFilePath =
            "MTEngine/Assets/Resources/SE/meteorite.mp3";
        static constexpr float kTutorialTargetRadius = 0.8f;
        static constexpr float kBgmVolume = 0.5f;
        static constexpr float kSoundEffectVolume = 0.7f;
        static constexpr float kMeteoriteSoundEffectVolume = 0.5f;

        using Clock = std::chrono::steady_clock;

        Player player_;
        PlayerBulletManager playerBulletManager_;
        GameCamera gameCamera_;
        TitleScnene titleScene_;
        GameScene gameScene_;
        ClearScene clearScene_;
        GameOverScene gameOverScene_;
        std::unique_ptr<MTEngine::Audio> currentBgm_;
        std::unique_ptr<MTEngine::Audio> chargeSoundEffect_;
        std::vector<std::unique_ptr<MTEngine::Audio>> soundEffects_;
        Clock::time_point previousFrameTime_{};
        std::vector<uint64_t> tutorialTargetIds_;
        uint64_t tutorialTargetId_ = 0;
        uint64_t tutorialNearestTargetIdAtLastInput_ = 0;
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
