#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "Enemy.h"

namespace MTEngine {
    class DebugCamera;
    class Input;
    class Renderer;
    class Scene;
    class Sprite;
    class TextureManager;
    struct SceneObject;
}

class GameCamera;
class Player;
class PlayerBulletManager;

enum class GameSceneResult {
    Playing,
    Cleared,
    GameOver
};

class GameScene {
public:
    bool Initialize(
        MTEngine::Scene& scene,
        MTEngine::Input& input,
        Player& player,
        PlayerBulletManager& playerBulletManager,
        GameCamera& gameCamera,
        MTEngine::Renderer& renderer);

    bool InitializeTutorialUI(
        MTEngine::Scene& scene,
        Player& player,
        PlayerBulletManager& playerBulletManager,
        MTEngine::Renderer& renderer);

    GameSceneResult Update(float deltaTime);

    void UpdateTutorialUI(float deltaTime);

    bool ConsumeBossProjectileFired();

    bool IsBossCharging() const;

    bool ConsumeMeteorImpacted();

    void DrawLockOnReticle(
        const MTEngine::DebugCamera& camera);

    void DrawTutorialLockOnReticle(
        const MTEngine::DebugCamera& camera,
        uint64_t targetObjectId,
        float targetRadius);

    void DrawUltimateChargeUI();

    void DrawBossHealthUI();

    void DrawPlayerHealthUI();

    void DrawTutorialGuideUI();

private:
    bool FindField();

    bool InitializeLockOnReticle();

    bool InitializeUltimateChargeUI();

    bool InitializeBossHealthUI();

    bool InitializePlayerHealthUI();

    bool InitializeTutorialGuideUI();

    void DrawLockOnReticleForTarget(
        const MTEngine::DebugCamera& camera,
        const MTEngine::SceneObject& targetObject,
        float targetRadius);

    void SelectNearestTarget(
        const MTEngine::Vector3& referencePosition);

    void UpdateTargetSelection(
        const MTEngine::Vector3& playerPosition);

    std::vector<uint64_t> GetTargetsSortedByDistance(
        const MTEngine::Vector3& referencePosition) const;

    void KeepInsideField(
        MTEngine::SceneObject& object,
        float radius) const;

    MTEngine::Scene* scene_ = nullptr;
    MTEngine::Input* input_ = nullptr;
    Player* player_ = nullptr;
    PlayerBulletManager* playerBulletManager_ = nullptr;
    GameCamera* gameCamera_ = nullptr;
    MTEngine::Renderer* renderer_ = nullptr;
    std::unique_ptr<MTEngine::Sprite> lockOnReticleSprite_;
    std::unique_ptr<MTEngine::TextureManager>
        lockOnReticleTextureManager_;
    std::unique_ptr<MTEngine::Sprite> ultimateChargeFrameSprite_;
    std::vector<std::unique_ptr<MTEngine::Sprite>>
        ultimateChargeSegmentSprites_;
    std::unique_ptr<MTEngine::Sprite> bossHealthFrameSprite_;
    std::unique_ptr<MTEngine::Sprite> bossHealthFillSprite_;
    std::vector<std::unique_ptr<MTEngine::Sprite>>
        playerHealthIconSprites_;
    std::unique_ptr<MTEngine::Sprite> tutorialControlsSprite_;
    std::unique_ptr<MTEngine::Sprite> tutorialSkipSprite_;
    Enemy enemy_;
    uint64_t fieldObjectId_ = 0;
    uint64_t targetObjectId_ = 0;
    uint64_t nearestTargetIdAtLastInput_ = 0;
    float lockOnReticleAnimationTime_ = 0.0f;

    static constexpr float kPlayerRadius = 0.6f;
    static constexpr float kLockOnReticleRadiusMultiplier = 1.1f;
    static constexpr float kLockOnReticleMinimumDiameter = 80.0f;
    static constexpr float kLockOnReticlePulseAmount = 0.08f;
    static constexpr float kLockOnReticlePulseSpeed = 4.0f;
    static constexpr float kLockOnReticleRotationSpeed = 1.5f;
    static constexpr float kLockOnReticleSpriteSize = 256.0f;
    static constexpr float kBossModelCenterHeight = 0.525f;
    static constexpr float kMinionModelCenterHeight = 0.345f;
    static constexpr float kUltimateChargeUISize = 160.0f;
    static constexpr float kUltimateChargeUIMargin = 16.0f;
    static constexpr int kUltimateChargeSegmentCount = 10;
    static constexpr int kHitsPerUltimateSegment = 5;
    static constexpr float kBossHealthUIWidth = 900.0f;
    static constexpr float kBossHealthUIHeight = 120.0f;
    static constexpr float kBossHealthUITop = 12.0f;
    static constexpr float kBossHealthFillOffsetX = 57.0f;
    static constexpr float kBossHealthFillOffsetY = 66.0f;
    static constexpr float kBossHealthFillWidth = 789.0f;
    static constexpr float kBossHealthFillHeight = 22.0f;
    static constexpr int kPlayerHealthIconCount = 3;
    static constexpr float kPlayerHealthIconSize = 72.0f;
    static constexpr float kPlayerHealthIconSpacing = 8.0f;
    static constexpr float kPlayerHealthUIMargin = 24.0f;
    static constexpr float kTutorialControlsUIWidth = 478.0f;
    static constexpr float kTutorialControlsUIHeight = 214.0f;
    static constexpr float kTutorialSkipUIWidth = 280.0f;
    static constexpr float kTutorialSkipUIHeight = 40.0f;
    static constexpr float kTutorialGuideUIMargin = 20.0f;
};

