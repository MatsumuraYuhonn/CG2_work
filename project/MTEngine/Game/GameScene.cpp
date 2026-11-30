#include "GameScene.h"

#include <algorithm>
#include <cmath>

#include "GameCamera.h"
#include "Player.h"
#include "PlayerBulletManager.h"
#include "MTEngine/Engine/Input/Input.h"
#include "MTEngine/Engine/Math/Matrix.h"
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
}

bool GameScene::Initialize(
    MTEngine::Scene& scene,
    MTEngine::Input& input,
    Player& player,
    PlayerBulletManager& playerBulletManager,
    GameCamera& gameCamera) {

    scene_ = &scene;
    input_ = &input;
    player_ = &player;
    playerBulletManager_ = &playerBulletManager;
    gameCamera_ = &gameCamera;

    const bool isPlayerInitialized =
        player_->Initialize(scene, input);
    const bool isBulletManagerInitialized =
        playerBulletManager_->Initialize(scene);
    const bool isEnemyInitialized =
        enemy_.Initialize(scene);
    const bool isFieldInitialized = FindField();

    gameCamera_->Initialize(input);

    return isPlayerInitialized &&
        isBulletManagerInitialized &&
        isEnemyInitialized &&
        isFieldInitialized;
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
        return GameSceneResult::GameOver;
    }

    if (!enemyObject) {
        return GameSceneResult::Cleared;
    }

    const MTEngine::Vector3 enemyPosition =
        enemyObject->transform.translate;

    player_->FaceTarget(enemyPosition);

    const bool didHitEnemy = playerBulletManager_->Update(
        deltaTime,
        playerPosition,
        enemyPosition,
        enemy_.GetCollisionRadius());

    if (didHitEnemy) {
        enemy_.TakeDamage(1);
    }

    if (enemy_.IsDead()) {
        return GameSceneResult::Cleared;
    }

    return GameSceneResult::Playing;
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
