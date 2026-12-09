#include "GameScene.h"

#include <algorithm>
#include <cmath>

#include "GameCamera.h"
#include "Player.h"
#include "PlayerBulletManager.h"
#include "MTEngine/Engine/Input/Input.h"
#include "MTEngine/Engine/Math/Matrix.h"
#include "MTEngine/Engine/Base/Window.h"
#include "MTEngine/Engine/Debug/DebugCamera.h"
#include "MTEngine/Engine/Graphics/PipelineManager.h"
#include "MTEngine/Engine/Graphics/Renderer.h"
#include "MTEngine/Engine/Graphics/Sprite.h"
#include "MTEngine/Engine/Graphics/TextureManager.h"
#include "MTEngine/Engine/Scene/Scene.h"
#include "MTEngine/Engine/Scene/SceneObject.h"

namespace {
    MTEngine::Vector3 TransformPoint(
        const MTEngine::Vector3& point,
        const MTEngine::Matrix4x4& matrix) {

        MTEngine::Vector3 result{};
        result.x = point.x * matrix.m[0][0] +
            point.y * matrix.m[1][0] +
            point.z * matrix.m[2][0] +
            matrix.m[3][0];
        result.y = point.x * matrix.m[0][1] +
            point.y * matrix.m[1][1] +
            point.z * matrix.m[2][1] +
            matrix.m[3][1];
        result.z = point.x * matrix.m[0][2] +
            point.y * matrix.m[1][2] +
            point.z * matrix.m[2][2] +
            matrix.m[3][2];
        return result;
    }

    bool ProjectToScreen(
        const MTEngine::Vector3& worldPosition,
        const MTEngine::Matrix4x4& viewProjection,
        MTEngine::Vector2& screenPosition) {

        const float clipX =
            worldPosition.x * viewProjection.m[0][0] +
            worldPosition.y * viewProjection.m[1][0] +
            worldPosition.z * viewProjection.m[2][0] +
            viewProjection.m[3][0];
        const float clipY =
            worldPosition.x * viewProjection.m[0][1] +
            worldPosition.y * viewProjection.m[1][1] +
            worldPosition.z * viewProjection.m[2][1] +
            viewProjection.m[3][1];
        const float clipW =
            worldPosition.x * viewProjection.m[0][3] +
            worldPosition.y * viewProjection.m[1][3] +
            worldPosition.z * viewProjection.m[2][3] +
            viewProjection.m[3][3];

        if (clipW <= 0.001f) {
            return false;
        }

        const float inverseW = 1.0f / clipW;
        const float normalizedX = clipX * inverseW;
        const float normalizedY = clipY * inverseW;
        screenPosition.x =
            (normalizedX + 1.0f) * 0.5f *
            static_cast<float>(MTEngine::Window::kClientWidth);
        screenPosition.y =
            (1.0f - normalizedY) * 0.5f *
            static_cast<float>(MTEngine::Window::kClientHeight);
        return true;
    }

    MTEngine::Matrix4x4 MakeSpriteProjectionMatrix() {
        MTEngine::Matrix4x4 result{};
        result.m[0][0] =
            2.0f / static_cast<float>(MTEngine::Window::kClientWidth);
        result.m[1][1] =
            -2.0f / static_cast<float>(MTEngine::Window::kClientHeight);
        result.m[2][2] = 1.0f;
        result.m[3][0] = -1.0f;
        result.m[3][1] = 1.0f;
        result.m[3][3] = 1.0f;
        return result;
    }
}

bool GameScene::Initialize(
    MTEngine::Scene& scene,
    MTEngine::Input& input,
    Player& player,
    PlayerBulletManager& playerBulletManager,
    GameCamera& gameCamera,
    MTEngine::Renderer& renderer) {

    scene_ = &scene;
    input_ = &input;
    player_ = &player;
    playerBulletManager_ = &playerBulletManager;
    gameCamera_ = &gameCamera;
    renderer_ = &renderer;
    targetObjectId_ = 0;
    nearestTargetIdAtLastInput_ = 0;
    lockOnReticleAnimationTime_ = 0.0f;

    const bool isPlayerInitialized =
        player_->Initialize(scene, input);
    const bool isBulletManagerInitialized =
        playerBulletManager_->Initialize(scene);
    const bool isEnemyInitialized =
        enemy_.Initialize(scene);
    const bool isFieldInitialized = FindField();
    const bool isLockOnReticleInitialized =
        InitializeLockOnReticle();
    const bool isUltimateChargeUIInitialized =
        InitializeUltimateChargeUI();
    const bool isBossHealthUIInitialized =
        InitializeBossHealthUI();
    const bool isPlayerHealthUIInitialized =
        InitializePlayerHealthUI();

    gameCamera_->Initialize(input);

    return isPlayerInitialized &&
        isBulletManagerInitialized &&
        isEnemyInitialized &&
        isFieldInitialized &&
        isLockOnReticleInitialized &&
        isUltimateChargeUIInitialized &&
        isBossHealthUIInitialized &&
        isPlayerHealthUIInitialized;
}

bool GameScene::InitializeTutorialUI(
    MTEngine::Scene& scene,
    Player& player,
    PlayerBulletManager& playerBulletManager,
    MTEngine::Renderer& renderer) {

    scene_ = &scene;
    player_ = &player;
    playerBulletManager_ = &playerBulletManager;
    renderer_ = &renderer;
    lockOnReticleAnimationTime_ = 0.0f;

    const bool isLockOnReticleInitialized =
        InitializeLockOnReticle();
    const bool isUltimateChargeUIInitialized =
        InitializeUltimateChargeUI();
    const bool isPlayerHealthUIInitialized =
        InitializePlayerHealthUI();
    const bool isTutorialGuideUIInitialized =
        InitializeTutorialGuideUI();

    return isLockOnReticleInitialized &&
        isUltimateChargeUIInitialized &&
        isPlayerHealthUIInitialized &&
        isTutorialGuideUIInitialized;
}

GameSceneResult GameScene::Update(float deltaTime) {
    if (!scene_ ||
        !input_ ||
        !player_ ||
        !playerBulletManager_ ||
        !gameCamera_) {
        return GameSceneResult::Playing;
    }

    player_->Update(deltaTime);

    MTEngine::SceneObject* playerObject =
        player_->GetSceneObject();
    MTEngine::SceneObject* enemyObject =
        enemy_.GetSceneObject();

    if (playerObject) {
        KeepInsideField(*playerObject, kPlayerRadius);
    }

    if (enemy_.IsDead()) {
        return GameSceneResult::Cleared;
    }

    if (!playerObject) {
        return GameSceneResult::GameOver;
    }

    const MTEngine::Vector3 playerPosition =
        playerObject->transform.translate;
    const bool didEnemyAttackHitPlayer = enemy_.Update(
        deltaTime,
        playerPosition);

    if (enemy_.DidMeteorImpactThisFrame()) {
        gameCamera_->StartShake();
    }

    gameCamera_->Update(
        *input_,
        playerPosition,
        deltaTime);

    playerObject = player_->GetSceneObject();
    enemyObject = enemy_.GetSceneObject();

    if (!playerObject) {
        return GameSceneResult::GameOver;
    }

    if (enemyObject) {
        KeepInsideField(
            *enemyObject,
            enemy_.GetCollisionRadius());
    }

    if (!player_->IsDodging() &&
        (didEnemyAttackHitPlayer ||
         enemy_.IsTouchingPlayer(*playerObject))) {
        player_->TakeDamage(1);

        if (player_->IsDead()) {
            return GameSceneResult::GameOver;
        }
    }

    if (!enemyObject) {
        return GameSceneResult::Cleared;
    }

    UpdateTargetSelection(playerPosition);

    const MTEngine::SceneObject* targetObject =
        enemy_.GetAttackTarget(targetObjectId_);

    if (!targetObject) {
        return GameSceneResult::Playing;
    }

    const MTEngine::Vector3 targetPosition =
        targetObject->transform.translate;

    player_->FaceTarget(targetPosition);

    if (input_->TriggerKey(DIK_UP)) {
        playerBulletManager_->TryActivateUltimate();
    }

    std::vector<PlayerAttackTarget> attackTargets;
    const std::vector<uint64_t> attackTargetIds =
        enemy_.GetAttackTargetIds();

    for (uint64_t attackTargetId : attackTargetIds) {
        const MTEngine::SceneObject* attackTargetObject =
            enemy_.GetAttackTarget(attackTargetId);

        if (!attackTargetObject) {
            continue;
        }

        PlayerAttackTarget attackTarget;
        attackTarget.objectId = attackTargetId;
        attackTarget.position =
            attackTargetObject->transform.translate;
        attackTarget.radius =
            enemy_.GetAttackTargetCollisionRadius(attackTargetId);
        attackTargets.push_back(attackTarget);
    }

    const std::vector<PlayerAttackHit> hits =
        playerBulletManager_->Update(
        deltaTime,
        playerPosition,
        targetPosition,
        attackTargets);

    for (const PlayerAttackHit& hit : hits) {
        enemy_.TakeDamage(
            hit.targetObjectId,
            hit.damage);
    }

    if (!enemy_.GetAttackTarget(targetObjectId_)) {
        SelectNearestTarget(playerPosition);
    }

    if (enemy_.IsDead()) {
        return GameSceneResult::Cleared;
    }

    lockOnReticleAnimationTime_ += deltaTime;

    return GameSceneResult::Playing;
}

void GameScene::UpdateTutorialUI(float deltaTime) {
    lockOnReticleAnimationTime_ += deltaTime;
}

bool GameScene::ConsumeBossProjectileFired() {
    return enemy_.ConsumeProjectileFired();
}

bool GameScene::IsBossCharging() const {
    return enemy_.IsCharging();
}

bool GameScene::ConsumeMeteorImpacted() {
    return enemy_.ConsumeMeteorImpacted();
}

bool GameScene::InitializeLockOnReticle() {
    if (!renderer_ ||
        !renderer_->GetDevice() ||
        !renderer_->GetCommandList()) {
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D12Device> device =
        renderer_->GetDevice();
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList =
        renderer_->GetCommandList();

    lockOnReticleTextureManager_ =
        std::make_unique<MTEngine::TextureManager>();
    lockOnReticleTextureManager_->Initialize(
        device,
        renderer_->GetSrvHeapManager());

    constexpr const char* kTexturePath =
        "MTEngine/Assets/Resources/ui/lock_on_reticle.png";

    if (!lockOnReticleTextureManager_->Load(
        kTexturePath,
        commandList)) {
        return false;
    }

    D3D12_GPU_DESCRIPTOR_HANDLE textureHandle{};
    if (!lockOnReticleTextureManager_->TryGetGPUDescriptorHandle(
        kTexturePath,
        textureHandle)) {
        return false;
    }

    lockOnReticleSprite_ = std::make_unique<MTEngine::Sprite>();
    lockOnReticleSprite_->Initialize(
        device,
        static_cast<uint32_t>(kLockOnReticleSpriteSize),
        static_cast<uint32_t>(kLockOnReticleSpriteSize),
        textureHandle);
    return true;
}

bool GameScene::InitializeUltimateChargeUI() {
    if (!renderer_ ||
        !lockOnReticleTextureManager_ ||
        !renderer_->GetDevice() ||
        !renderer_->GetCommandList()) {
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D12Device> device =
        renderer_->GetDevice();
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList =
        renderer_->GetCommandList();
    constexpr const char* kFrameTexturePath =
        "MTEngine/Assets/Resources/ui/ultimate_charge_frame.png";
    constexpr const char* kSegmentTexturePath =
        "MTEngine/Assets/Resources/ui/ultimate_charge_segment.png";

    if (!lockOnReticleTextureManager_->Load(
        kFrameTexturePath,
        commandList) ||
        !lockOnReticleTextureManager_->Load(
            kSegmentTexturePath,
            commandList)) {
        return false;
    }

    D3D12_GPU_DESCRIPTOR_HANDLE frameTextureHandle{};
    D3D12_GPU_DESCRIPTOR_HANDLE segmentTextureHandle{};

    if (!lockOnReticleTextureManager_->TryGetGPUDescriptorHandle(
        kFrameTexturePath,
        frameTextureHandle) ||
        !lockOnReticleTextureManager_->TryGetGPUDescriptorHandle(
            kSegmentTexturePath,
            segmentTextureHandle)) {
        return false;
    }

    const uint32_t spriteSize =
        static_cast<uint32_t>(kUltimateChargeUISize);
    ultimateChargeFrameSprite_ =
        std::make_unique<MTEngine::Sprite>();
    ultimateChargeFrameSprite_->Initialize(
        device,
        spriteSize,
        spriteSize,
        frameTextureHandle);

    ultimateChargeSegmentSprites_.clear();

    for (int index = 0;
         index < kUltimateChargeSegmentCount;
         ++index) {
        auto segmentSprite = std::make_unique<MTEngine::Sprite>();
        segmentSprite->Initialize(
            device,
            spriteSize,
            spriteSize,
            segmentTextureHandle);
        ultimateChargeSegmentSprites_.push_back(
            std::move(segmentSprite));
    }

    return true;
}

bool GameScene::InitializeBossHealthUI() {
    if (!renderer_ ||
        !lockOnReticleTextureManager_ ||
        !renderer_->GetDevice() ||
        !renderer_->GetCommandList()) {
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D12Device> device =
        renderer_->GetDevice();
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList =
        renderer_->GetCommandList();
    constexpr const char* kFrameTexturePath =
        "MTEngine/Assets/Resources/ui/boss_hp_frame.png";
    constexpr const char* kFillTexturePath =
        "MTEngine/Assets/Resources/ui/boss_hp_fill.png";

    if (!lockOnReticleTextureManager_->Load(
        kFrameTexturePath,
        commandList) ||
        !lockOnReticleTextureManager_->Load(
            kFillTexturePath,
            commandList)) {
        return false;
    }

    D3D12_GPU_DESCRIPTOR_HANDLE frameTextureHandle{};
    D3D12_GPU_DESCRIPTOR_HANDLE fillTextureHandle{};

    if (!lockOnReticleTextureManager_->TryGetGPUDescriptorHandle(
        kFrameTexturePath,
        frameTextureHandle) ||
        !lockOnReticleTextureManager_->TryGetGPUDescriptorHandle(
            kFillTexturePath,
            fillTextureHandle)) {
        return false;
    }

    bossHealthFrameSprite_ = std::make_unique<MTEngine::Sprite>();
    bossHealthFrameSprite_->Initialize(
        device,
        static_cast<uint32_t>(kBossHealthUIWidth),
        static_cast<uint32_t>(kBossHealthUIHeight),
        frameTextureHandle);
    bossHealthFillSprite_ = std::make_unique<MTEngine::Sprite>();
    bossHealthFillSprite_->Initialize(
        device,
        static_cast<uint32_t>(kBossHealthFillWidth),
        static_cast<uint32_t>(kBossHealthFillHeight),
        fillTextureHandle);
    return true;
}

bool GameScene::InitializePlayerHealthUI() {
    if (!renderer_ ||
        !lockOnReticleTextureManager_ ||
        !renderer_->GetDevice() ||
        !renderer_->GetCommandList()) {
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D12Device> device =
        renderer_->GetDevice();
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList =
        renderer_->GetCommandList();
    constexpr const char* kTexturePath =
        "MTEngine/Assets/Resources/ui/player_hp_icon.png";

    if (!lockOnReticleTextureManager_->Load(
        kTexturePath,
        commandList)) {
        return false;
    }

    D3D12_GPU_DESCRIPTOR_HANDLE textureHandle{};
    if (!lockOnReticleTextureManager_->TryGetGPUDescriptorHandle(
        kTexturePath,
        textureHandle)) {
        return false;
    }

    playerHealthIconSprites_.clear();
    const uint32_t spriteSize =
        static_cast<uint32_t>(kPlayerHealthIconSize);

    for (int index = 0;
         index < kPlayerHealthIconCount;
         ++index) {
        auto iconSprite = std::make_unique<MTEngine::Sprite>();
        iconSprite->Initialize(
            device,
            spriteSize,
            spriteSize,
            textureHandle);
        playerHealthIconSprites_.push_back(std::move(iconSprite));
    }

    return true;
}

bool GameScene::InitializeTutorialGuideUI() {
    if (!renderer_ ||
        !lockOnReticleTextureManager_ ||
        !renderer_->GetDevice() ||
        !renderer_->GetCommandList()) {
        return false;
    }

    Microsoft::WRL::ComPtr<ID3D12Device> device =
        renderer_->GetDevice();
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList =
        renderer_->GetCommandList();
    constexpr const char* kControlsTexturePath =
        "MTEngine/Assets/Resources/sousa.png";
    constexpr const char* kSkipTexturePath =
        "MTEngine/Assets/Resources/skip.png";

    if (!lockOnReticleTextureManager_->Load(
        kControlsTexturePath,
        commandList) ||
        !lockOnReticleTextureManager_->Load(
            kSkipTexturePath,
            commandList)) {
        return false;
    }

    D3D12_GPU_DESCRIPTOR_HANDLE controlsTextureHandle{};
    D3D12_GPU_DESCRIPTOR_HANDLE skipTextureHandle{};

    if (!lockOnReticleTextureManager_->TryGetGPUDescriptorHandle(
        kControlsTexturePath,
        controlsTextureHandle) ||
        !lockOnReticleTextureManager_->TryGetGPUDescriptorHandle(
            kSkipTexturePath,
            skipTextureHandle)) {
        return false;
    }

    tutorialControlsSprite_ = std::make_unique<MTEngine::Sprite>();
    tutorialControlsSprite_->Initialize(
        device,
        static_cast<uint32_t>(kTutorialControlsUIWidth),
        static_cast<uint32_t>(kTutorialControlsUIHeight),
        controlsTextureHandle);
    tutorialSkipSprite_ = std::make_unique<MTEngine::Sprite>();
    tutorialSkipSprite_->Initialize(
        device,
        static_cast<uint32_t>(kTutorialSkipUIWidth),
        static_cast<uint32_t>(kTutorialSkipUIHeight),
        skipTextureHandle);
    return true;
}

void GameScene::DrawLockOnReticle(
    const MTEngine::DebugCamera& camera) {

    if (!renderer_ || !lockOnReticleSprite_) {
        return;
    }

    const MTEngine::SceneObject* targetObject =
        enemy_.GetAttackTarget(targetObjectId_);

    if (!targetObject) {
        return;
    }

    const float targetRadius =
        enemy_.GetAttackTargetCollisionRadius(targetObjectId_);

    DrawLockOnReticleForTarget(
        camera,
        *targetObject,
        targetRadius);
}

void GameScene::DrawTutorialLockOnReticle(
    const MTEngine::DebugCamera& camera,
    uint64_t targetObjectId,
    float targetRadius) {

    if (!scene_) {
        return;
    }

    const MTEngine::SceneObject* targetObject =
        scene_->FindObject(targetObjectId);

    if (!targetObject) {
        return;
    }

    DrawLockOnReticleForTarget(
        camera,
        *targetObject,
        targetRadius);
}

void GameScene::DrawLockOnReticleForTarget(
    const MTEngine::DebugCamera& camera,
    const MTEngine::SceneObject& targetObject,
    float targetRadius) {

    if (!renderer_ || !lockOnReticleSprite_) {
        return;
    }

    MTEngine::Vector3 targetCenter =
        targetObject.transform.translate;
    float modelCenterHeight = kMinionModelCenterHeight;

    if (targetObject.name == "Enemy") {
        modelCenterHeight = kBossModelCenterHeight;
    }

    targetCenter.y +=
        std::abs(targetObject.transform.scale.y) *
        modelCenterHeight;

    const MTEngine::Matrix4x4 viewProjection =
        MTEngine::Multiply(
            camera.GetViewMatrix(),
            camera.GetProjectionMatrix());
    MTEngine::Vector2 screenCenter{};

    if (!ProjectToScreen(
        targetCenter,
        viewProjection,
        screenCenter)) {
        return;
    }

    const MTEngine::Matrix4x4 cameraWorld =
        MTEngine::Inverse(camera.GetViewMatrix());
    MTEngine::Vector3 radiusPosition = targetCenter;
    radiusPosition.x += cameraWorld.m[0][0] * targetRadius;
    radiusPosition.y += cameraWorld.m[0][1] * targetRadius;
    radiusPosition.z += cameraWorld.m[0][2] * targetRadius;

    MTEngine::Vector2 radiusScreenPosition{};
    if (!ProjectToScreen(
        radiusPosition,
        viewProjection,
        radiusScreenPosition)) {
        return;
    }

    const float radiusDifferenceX =
        radiusScreenPosition.x - screenCenter.x;
    const float radiusDifferenceY =
        radiusScreenPosition.y - screenCenter.y;
    const float screenRadius = std::sqrt(
        radiusDifferenceX * radiusDifferenceX +
        radiusDifferenceY * radiusDifferenceY);
    float diameter =
        screenRadius * 2.0f *
        kLockOnReticleRadiusMultiplier;

    if (diameter < kLockOnReticleMinimumDiameter) {
        diameter = kLockOnReticleMinimumDiameter;
    }

    const float pulseScale =
        1.0f +
        std::sin(
            lockOnReticleAnimationTime_ *
            kLockOnReticlePulseSpeed) *
        kLockOnReticlePulseAmount;
    const float spriteScale =
        diameter * pulseScale /
        kLockOnReticleSpriteSize;
    const float rotation =
        -lockOnReticleAnimationTime_ *
        kLockOnReticleRotationSpeed;
    const float halfSpriteSize =
        kLockOnReticleSpriteSize * 0.5f;
    const float scaledHalfSize =
        halfSpriteSize * spriteScale;
    const float cosine = std::cos(rotation);
    const float sine = std::sin(rotation);
    const float rotatedCenterX =
        scaledHalfSize * cosine +
        scaledHalfSize * sine;
    const float rotatedCenterY =
        -scaledHalfSize * sine +
        scaledHalfSize * cosine;

    lockOnReticleSprite_->transform.scale = {
        spriteScale,
        spriteScale,
        1.0f
    };
    lockOnReticleSprite_->transform.rotate = {
        0.0f,
        0.0f,
        rotation
    };
    lockOnReticleSprite_->transform.translate = {
        screenCenter.x - rotatedCenterX,
        screenCenter.y - rotatedCenterY,
        0.0f
    };
    lockOnReticleSprite_->Update(
        MakeSpriteProjectionMatrix());

    renderer_->SetPipelineState(
        MTEngine::BlendMode::kBlendModeNormal,
        MTEngine::DepthWriteMode::kDisable);
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList =
        renderer_->GetCommandList();
    lockOnReticleSprite_->Draw(commandList, nullptr);
    renderer_->SetPipelineState(
        MTEngine::BlendMode::kBlendModeNormal,
        MTEngine::DepthWriteMode::kEnable);
}

void GameScene::DrawUltimateChargeUI() {
    if (!renderer_ ||
        !playerBulletManager_ ||
        !ultimateChargeFrameSprite_) {
        return;
    }

    const float uiLeft = kUltimateChargeUIMargin;
    const float uiTop =
        static_cast<float>(MTEngine::Window::kClientHeight) -
        kUltimateChargeUISize -
        kUltimateChargeUIMargin;
    const float halfSize = kUltimateChargeUISize * 0.5f;
    const float centerX = uiLeft + halfSize;
    const float centerY = uiTop + halfSize;
    const MTEngine::Matrix4x4 projection =
        MakeSpriteProjectionMatrix();

    ultimateChargeFrameSprite_->transform.scale = {
        1.0f,
        1.0f,
        1.0f
    };
    ultimateChargeFrameSprite_->transform.rotate = {};
    ultimateChargeFrameSprite_->transform.translate = {
        uiLeft,
        uiTop,
        0.0f
    };
    ultimateChargeFrameSprite_->Update(projection);

    int filledSegmentCount =
        playerBulletManager_->GetHitCountTowardUltimate() /
        kHitsPerUltimateSegment;
    const bool isUltimateReady =
        playerBulletManager_->GetUltimateChargeCount() > 0;

    if (isUltimateReady) {
        filledSegmentCount = kUltimateChargeSegmentCount;
    }

    filledSegmentCount = std::clamp(
        filledSegmentCount,
        0,
        kUltimateChargeSegmentCount);

    renderer_->SetPipelineState(
        MTEngine::BlendMode::kBlendModeNormal,
        MTEngine::DepthWriteMode::kDisable);
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList =
        renderer_->GetCommandList();
    ultimateChargeFrameSprite_->Draw(commandList, nullptr);

    constexpr float kFullCircle = 6.283185307f;
    float readyAlpha = 1.0f;

    if (isUltimateReady) {
        readyAlpha =
            0.85f +
            std::sin(lockOnReticleAnimationTime_ * 5.0f) *
            0.15f;
    }

    for (int index = 0;
         index < filledSegmentCount;
         ++index) {
        MTEngine::Sprite* segmentSprite =
            ultimateChargeSegmentSprites_[index].get();

        if (!segmentSprite) {
            continue;
        }

        const float rotation =
            -kFullCircle * static_cast<float>(index) /
            static_cast<float>(kUltimateChargeSegmentCount);
        const float cosine = std::cos(rotation);
        const float sine = std::sin(rotation);
        const float rotatedCenterX =
            halfSize * cosine + halfSize * sine;
        const float rotatedCenterY =
            -halfSize * sine + halfSize * cosine;

        segmentSprite->transform.scale = {
            1.0f,
            1.0f,
            1.0f
        };
        segmentSprite->transform.rotate = {
            0.0f,
            0.0f,
            rotation
        };
        segmentSprite->transform.translate = {
            centerX - rotatedCenterX,
            centerY - rotatedCenterY,
            0.0f
        };
        segmentSprite->color = {
            1.0f,
            1.0f,
            1.0f,
            readyAlpha
        };
        segmentSprite->Update(projection);
        segmentSprite->Draw(commandList, nullptr);
    }

    renderer_->SetPipelineState(
        MTEngine::BlendMode::kBlendModeNormal,
        MTEngine::DepthWriteMode::kEnable);
}

void GameScene::DrawBossHealthUI() {
    if (!renderer_ ||
        !bossHealthFrameSprite_ ||
        !bossHealthFillSprite_) {
        return;
    }

    const float frameLeft =
        (static_cast<float>(MTEngine::Window::kClientWidth) -
         kBossHealthUIWidth) *
        0.5f;
    const MTEngine::Matrix4x4 projection =
        MakeSpriteProjectionMatrix();

    bossHealthFrameSprite_->transform.scale = {
        1.0f,
        1.0f,
        1.0f
    };
    bossHealthFrameSprite_->transform.rotate = {};
    bossHealthFrameSprite_->transform.translate = {
        frameLeft,
        kBossHealthUITop,
        0.0f
    };
    bossHealthFrameSprite_->uvTransform = {};
    bossHealthFrameSprite_->uvTransform.scale = {
        1.0f,
        1.0f,
        1.0f
    };
    bossHealthFrameSprite_->Update(projection);

    const float healthRate = enemy_.GetHealthRate();
    bossHealthFillSprite_->transform.scale = {
        healthRate,
        1.0f,
        1.0f
    };
    bossHealthFillSprite_->transform.rotate = {};
    bossHealthFillSprite_->transform.translate = {
        frameLeft + kBossHealthFillOffsetX,
        kBossHealthUITop + kBossHealthFillOffsetY,
        0.0f
    };
    bossHealthFillSprite_->uvTransform = {};
    bossHealthFillSprite_->uvTransform.scale = {
        healthRate,
        1.0f,
        1.0f
    };
    bossHealthFillSprite_->Update(projection);

    renderer_->SetPipelineState(
        MTEngine::BlendMode::kBlendModeNormal,
        MTEngine::DepthWriteMode::kDisable);
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList =
        renderer_->GetCommandList();
    bossHealthFrameSprite_->Draw(commandList, nullptr);

    if (healthRate > 0.0f) {
        bossHealthFillSprite_->Draw(commandList, nullptr);
    }

    renderer_->SetPipelineState(
        MTEngine::BlendMode::kBlendModeNormal,
        MTEngine::DepthWriteMode::kEnable);
}

void GameScene::DrawPlayerHealthUI() {
    if (!renderer_ ||
        !player_ ||
        playerHealthIconSprites_.empty()) {
        return;
    }

    const MTEngine::SceneObject* playerObject =
        player_->GetSceneObject();

    if (!playerObject) {
        return;
    }

    const int currentHealth = std::clamp(
        playerObject->hp,
        0,
        kPlayerHealthIconCount);
    const float totalWidth =
        kPlayerHealthIconSize *
        static_cast<float>(kPlayerHealthIconCount) +
        kPlayerHealthIconSpacing *
        static_cast<float>(kPlayerHealthIconCount - 1);
    const float uiLeft =
        static_cast<float>(MTEngine::Window::kClientWidth) -
        totalWidth -
        kPlayerHealthUIMargin;
    const float uiTop =
        static_cast<float>(MTEngine::Window::kClientHeight) -
        kPlayerHealthIconSize -
        kPlayerHealthUIMargin;
    const MTEngine::Matrix4x4 projection =
        MakeSpriteProjectionMatrix();

    renderer_->SetPipelineState(
        MTEngine::BlendMode::kBlendModeNormal,
        MTEngine::DepthWriteMode::kDisable);
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList =
        renderer_->GetCommandList();

    for (int index = 0;
         index < currentHealth;
         ++index) {
        MTEngine::Sprite* iconSprite =
            playerHealthIconSprites_[index].get();

        if (!iconSprite) {
            continue;
        }

        iconSprite->transform.scale = {
            1.0f,
            1.0f,
            1.0f
        };
        iconSprite->transform.rotate = {};
        iconSprite->transform.translate = {
            uiLeft +
                static_cast<float>(index) *
                (kPlayerHealthIconSize + kPlayerHealthIconSpacing),
            uiTop,
            0.0f
        };
        iconSprite->color = {
            1.0f,
            1.0f,
            1.0f,
            1.0f
        };
        iconSprite->Update(projection);
        iconSprite->Draw(commandList, nullptr);
    }

    renderer_->SetPipelineState(
        MTEngine::BlendMode::kBlendModeNormal,
        MTEngine::DepthWriteMode::kEnable);
}

void GameScene::DrawTutorialGuideUI() {
    if (!renderer_ ||
        !tutorialControlsSprite_ ||
        !tutorialSkipSprite_) {
        return;
    }

    const MTEngine::Matrix4x4 projection =
        MakeSpriteProjectionMatrix();

    tutorialControlsSprite_->transform.scale = {
        1.0f,
        1.0f,
        1.0f
    };
    tutorialControlsSprite_->transform.rotate = {};
    tutorialControlsSprite_->transform.translate = {
        kTutorialGuideUIMargin,
        kTutorialGuideUIMargin,
        0.0f
    };
    tutorialControlsSprite_->Update(projection);

    const float skipLeft =
        (static_cast<float>(MTEngine::Window::kClientWidth) -
         kTutorialSkipUIWidth) *
        0.5f;
    const float skipTop =
        static_cast<float>(MTEngine::Window::kClientHeight) -
        kTutorialSkipUIHeight -
        kTutorialGuideUIMargin;

    tutorialSkipSprite_->transform.scale = {
        1.0f,
        1.0f,
        1.0f
    };
    tutorialSkipSprite_->transform.rotate = {};
    tutorialSkipSprite_->transform.translate = {
        skipLeft,
        skipTop,
        0.0f
    };
    tutorialSkipSprite_->Update(projection);

    renderer_->SetPipelineState(
        MTEngine::BlendMode::kBlendModeNormal,
        MTEngine::DepthWriteMode::kDisable);
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList =
        renderer_->GetCommandList();
    tutorialControlsSprite_->Draw(commandList, nullptr);
    tutorialSkipSprite_->Draw(commandList, nullptr);
    renderer_->SetPipelineState(
        MTEngine::BlendMode::kBlendModeNormal,
        MTEngine::DepthWriteMode::kEnable);
}

void GameScene::SelectNearestTarget(
    const MTEngine::Vector3& referencePosition) {

    const std::vector<uint64_t> targetIds =
        GetTargetsSortedByDistance(referencePosition);

    targetObjectId_ = 0;

    if (!targetIds.empty()) {
        targetObjectId_ = targetIds.front();
    }
}

void GameScene::UpdateTargetSelection(
    const MTEngine::Vector3& playerPosition) {

    std::vector<uint64_t> targetIds =
        GetTargetsSortedByDistance(playerPosition);

    if (targetIds.empty()) {
        targetObjectId_ = 0;
        nearestTargetIdAtLastInput_ = 0;
        return;
    }

    auto currentTarget = std::find(
        targetIds.begin(),
        targetIds.end(),
        targetObjectId_);

    if (currentTarget == targetIds.end()) {
        targetObjectId_ = targetIds.front();
        currentTarget = targetIds.begin();
    }

    const bool isRightTriggered =
        input_->TriggerKey(DIK_RIGHT);
    const bool isLeftTriggered =
        input_->TriggerKey(DIK_LEFT);

    if (!isRightTriggered && !isLeftTriggered) {
        return;
    }

    const uint64_t nearestTargetId = targetIds.front();

    if (nearestTargetId != nearestTargetIdAtLastInput_) {
        targetObjectId_ = nearestTargetId;
        nearestTargetIdAtLastInput_ = nearestTargetId;
        return;
    }

    nearestTargetIdAtLastInput_ = nearestTargetId;

    if (isRightTriggered) {
        ++currentTarget;

        if (currentTarget == targetIds.end()) {
            currentTarget = targetIds.begin();
        }

        targetObjectId_ = *currentTarget;
        return;
    }

    if (isLeftTriggered) {
        if (currentTarget == targetIds.begin()) {
            if (targetIds.size() > 1) {
                ++currentTarget;
                targetObjectId_ = *currentTarget;
            }

            return;
        }

        --currentTarget;
        targetObjectId_ = *currentTarget;
    }
}

std::vector<uint64_t> GameScene::GetTargetsSortedByDistance(
    const MTEngine::Vector3& referencePosition) const {

    std::vector<uint64_t> targetIds = enemy_.GetAttackTargetIds();

    std::sort(
        targetIds.begin(),
        targetIds.end(),
        [this, &referencePosition](uint64_t leftId, uint64_t rightId) {
            const MTEngine::SceneObject* leftObject =
                enemy_.GetAttackTarget(leftId);
            const MTEngine::SceneObject* rightObject =
                enemy_.GetAttackTarget(rightId);

            if (!leftObject) {
                return false;
            }

            if (!rightObject) {
                return true;
            }

            const float leftDifferenceX =
                leftObject->transform.translate.x - referencePosition.x;
            const float leftDifferenceZ =
                leftObject->transform.translate.z - referencePosition.z;
            const float rightDifferenceX =
                rightObject->transform.translate.x - referencePosition.x;
            const float rightDifferenceZ =
                rightObject->transform.translate.z - referencePosition.z;
            const float leftDistanceSquared =
                leftDifferenceX * leftDifferenceX +
                leftDifferenceZ * leftDifferenceZ;
            const float rightDistanceSquared =
                rightDifferenceX * rightDifferenceX +
                rightDifferenceZ * rightDifferenceZ;

            if (leftDistanceSquared == rightDistanceSquared) {
                return leftId < rightId;
            }

            return leftDistanceSquared < rightDistanceSquared;
        });

    return targetIds;
}

bool GameScene::FindField() {
    fieldObjectId_ = 0;

    if (!scene_) {
        return false;
    }

    for (const MTEngine::SceneObject& object :
         scene_->GetObjects()) {
        if (object.name == "Field" ||
            object.name == "Feild") {
            fieldObjectId_ = object.id;
            return true;
        }
    }

    return false;
}

void GameScene::KeepInsideField(
    MTEngine::SceneObject& object,
    float radius) const {

    if (!scene_ || fieldObjectId_ == 0) {
        return;
    }

    const MTEngine::SceneObject* field =
        scene_->FindObject(fieldObjectId_);

    if (!field) {
        return;
    }

    const float fieldScaleX =
        std::abs(field->transform.scale.x);
    const float fieldScaleY =
        std::abs(field->transform.scale.y);

    if (fieldScaleX <= 0.001f ||
        fieldScaleY <= 0.001f) {
        return;
    }

    const MTEngine::Matrix4x4 fieldWorld =
        MTEngine::MakeAffineMatrix(
            field->transform.scale,
            field->transform.rotate,
            field->transform.translate);
    const MTEngine::Matrix4x4 inverseFieldWorld =
        MTEngine::Inverse(fieldWorld);

    MTEngine::Vector3 localPosition =
        TransformPoint(
            object.transform.translate,
            inverseFieldWorld);

    const float localMarginX = radius / fieldScaleX;
    const float localMarginY = radius / fieldScaleY;
    float localLimitX = 1.0f - localMarginX;
    float localLimitY = 1.0f - localMarginY;

    if (localLimitX < 0.0f) {
        localLimitX = 0.0f;
    }

    if (localLimitY < 0.0f) {
        localLimitY = 0.0f;
    }

    localPosition.x = std::clamp(
        localPosition.x,
        -localLimitX,
        localLimitX);
    localPosition.y = std::clamp(
        localPosition.y,
        -localLimitY,
        localLimitY);

    object.transform.translate =
        TransformPoint(localPosition, fieldWorld);
}
