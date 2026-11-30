#include "PlayerBulletManager.h"

#include <cmath>

#include "MTEngine/Engine/Scene/Scene.h"
#include "MTEngine/Engine/Scene/SceneObject.h"

bool PlayerBulletManager::Initialize(
    MTEngine::Scene& scene) {

    scene_ = &scene;
    fireTimer_ = 0.0f;
    bullets_.clear();

    return true;
}

bool PlayerBulletManager::Update(
    float deltaTime,
    const MTEngine::Vector3& playerPosition,
    const MTEngine::Vector3& targetPosition,
    float targetRadius) {

    if (!scene_) {
        return false;
    }

    fireTimer_ -= deltaTime;

    if (fireTimer_ <= 0.0f) {
        Fire(playerPosition, targetPosition);
        fireTimer_ = kFireInterval;
    }

    return UpdateBullets(
        deltaTime,
        targetPosition,
        targetRadius);
}

void PlayerBulletManager::Fire(
    const MTEngine::Vector3& playerPosition,
    const MTEngine::Vector3& targetPosition) {

    if (!scene_) {
        return;
    }

    const float targetDirectionX =
        targetPosition.x - playerPosition.x;
    const float targetDirectionZ =
        targetPosition.z - playerPosition.z;
    const float horizontalLength = std::sqrt(
        targetDirectionX * targetDirectionX +
        targetDirectionZ * targetDirectionZ);

    if (horizontalLength <= 0.001f) {
        return;
    }

    const float frontX =
        targetDirectionX / horizontalLength;
    const float frontZ =
        targetDirectionZ / horizontalLength;

    MTEngine::Vector3 spawnPosition{};
    spawnPosition.x =
        playerPosition.x + frontX * kSpawnDistance;
    spawnPosition.y = playerPosition.y + 0.5f;
    spawnPosition.z =
        playerPosition.z + frontZ * kSpawnDistance;

    MTEngine::Vector3 direction{};
    direction.x = targetPosition.x - spawnPosition.x;
    direction.y = targetPosition.y - spawnPosition.y;
    direction.z = targetPosition.z - spawnPosition.z;

    const float directionLength = std::sqrt(
        direction.x * direction.x +
        direction.y * direction.y +
        direction.z * direction.z);

    if (directionLength <= 0.001f) {
        return;
    }

    direction.x /= directionLength;
    direction.y /= directionLength;
    direction.z /= directionLength;

    const uint64_t objectId = scene_->CreateObject(
        "PlayerBullet",
        "MTEngine/Assets/Resources/projectile/player_energy_bullet.obj");

    MTEngine::SceneObject* object =
        scene_->FindObject(objectId);

    if (!object) {
        return;
    }

    object->transform.translate = spawnPosition;

    object->transform.scale = {
        0.2f,
        0.2f,
        0.2f
    };

    Bullet bullet;
    bullet.objectId = objectId;
    bullet.direction = direction;
    bullet.remainingLife = kBulletLifeTime;

    bullets_.push_back(bullet);
}

bool PlayerBulletManager::UpdateBullets(
    float deltaTime,
    const MTEngine::Vector3& targetPosition,
    float targetRadius) {

    if (!scene_) {
        return false;
    }

    auto iterator = bullets_.begin();

    while (iterator != bullets_.end()) {
        MTEngine::SceneObject* object =
            scene_->FindObject(iterator->objectId);

        iterator->remainingLife -= deltaTime;

        if (!object ||
            iterator->remainingLife <= 0.0f) {

            scene_->RemoveObject(iterator->objectId);
            iterator = bullets_.erase(iterator);
            continue;
        }

        object->transform.translate.x +=
            iterator->direction.x *
            kBulletSpeed *
            deltaTime;

        object->transform.translate.y +=
            iterator->direction.y *
            kBulletSpeed *
            deltaTime;

        object->transform.translate.z +=
            iterator->direction.z *
            kBulletSpeed *
            deltaTime;

        const float differenceX =
            object->transform.translate.x - targetPosition.x;
        const float differenceY =
            object->transform.translate.y - targetPosition.y;
        const float differenceZ =
            object->transform.translate.z - targetPosition.z;
        const float distanceSquared =
            differenceX * differenceX +
            differenceY * differenceY +
            differenceZ * differenceZ;
        const float hitRadius =
            targetRadius + kBulletCollisionRadius;

        if (distanceSquared <= hitRadius * hitRadius) {
            scene_->RemoveObject(iterator->objectId);
            bullets_.erase(iterator);
            return true;
        }

        ++iterator;
    }

    return false;
}

void PlayerBulletManager::Clear() {
    if (scene_) {
        for (const Bullet& bullet : bullets_) {
            scene_->RemoveObject(bullet.objectId);
        }
    }

    bullets_.clear();
    fireTimer_ = 0.0f;
}
