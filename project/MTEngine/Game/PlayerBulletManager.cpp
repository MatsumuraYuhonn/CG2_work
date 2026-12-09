#include "PlayerBulletManager.h"

#include <cmath>

#include "MTEngine/Engine/Scene/Scene.h"
#include "MTEngine/Engine/Scene/SceneObject.h"

bool PlayerBulletManager::Initialize(
    MTEngine::Scene& scene) {

    scene_ = &scene;
    fireTimer_ = 0.0f;
    ultimateWaveTimer_ = 0.0f;
    hitCountTowardUltimate_ = 0;
    ultimateChargeCount_ = 0;
    ultimateWavesRemaining_ = 0;
    bullets_.clear();

    return true;
}

std::vector<PlayerAttackHit> PlayerBulletManager::Update(
    float deltaTime,
    const MTEngine::Vector3& playerPosition,
    const MTEngine::Vector3& targetPosition,
    const std::vector<PlayerAttackTarget>& targets) {

    if (!scene_) {
        return {};
    }

    fireTimer_ -= deltaTime;

    if (fireTimer_ <= 0.0f) {
        Fire(playerPosition, targetPosition);
        fireTimer_ = kFireInterval;
    }

    if (ultimateWavesRemaining_ > 0) {
        ultimateWaveTimer_ -= deltaTime;

        if (ultimateWaveTimer_ <= 0.0f) {
            FireUltimateBurst(playerPosition);
            --ultimateWavesRemaining_;
            ultimateWaveTimer_ = kUltimateWaveInterval;
        }
    }

    return UpdateBullets(deltaTime, targets);
}

bool PlayerBulletManager::TryActivateUltimate() {
    if (ultimateChargeCount_ <= 0 ||
        ultimateWavesRemaining_ > 0) {
        return false;
    }

    --ultimateChargeCount_;
    ultimateWavesRemaining_ = kUltimateWaveCount;
    ultimateWaveTimer_ = 0.0f;
    return true;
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

    CreateBullet(spawnPosition, direction, 1);
}

void PlayerBulletManager::FireInDirection(
    const MTEngine::Vector3& playerPosition,
    const MTEngine::Vector3& direction) {

    MTEngine::Vector3 spawnPosition = playerPosition;
    spawnPosition.x += direction.x * kSpawnDistance;
    spawnPosition.y += 0.5f;
    spawnPosition.z += direction.z * kSpawnDistance;
    CreateBullet(
        spawnPosition,
        direction,
        kUltimateBulletDamage);
}

void PlayerBulletManager::CreateBullet(
    const MTEngine::Vector3& spawnPosition,
    const MTEngine::Vector3& direction,
    int damage) {

    if (!scene_) {
        return;
    }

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
    bullet.damage = damage;

    bullets_.push_back(bullet);
}

void PlayerBulletManager::FireUltimateBurst(
    const MTEngine::Vector3& playerPosition) {

    constexpr float kFullCircle = 6.283185307f;

    for (int index = 0;
         index < kUltimateDirectionCount;
         ++index) {
        const float angle =
            kFullCircle * static_cast<float>(index) /
            static_cast<float>(kUltimateDirectionCount);
        MTEngine::Vector3 direction{};
        direction.x = std::sin(angle);
        direction.z = std::cos(angle);
        FireInDirection(playerPosition, direction);
    }
}

std::vector<PlayerAttackHit> PlayerBulletManager::UpdateBullets(
    float deltaTime,
    const std::vector<PlayerAttackTarget>& targets) {

    if (!scene_) {
        return {};
    }

    std::vector<PlayerAttackHit> hits;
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

        uint64_t hitTargetId = 0;

        for (const PlayerAttackTarget& target : targets) {
            const float differenceX =
                object->transform.translate.x - target.position.x;
            const float differenceY =
                object->transform.translate.y - target.position.y;
            const float differenceZ =
                object->transform.translate.z - target.position.z;
            const float distanceSquared =
                differenceX * differenceX +
                differenceY * differenceY +
                differenceZ * differenceZ;
            const float hitRadius =
                target.radius + kBulletCollisionRadius;

            if (distanceSquared <= hitRadius * hitRadius) {
                hitTargetId = target.objectId;
                break;
            }
        }

        if (hitTargetId != 0) {
            const int bulletDamage = iterator->damage;
            scene_->RemoveObject(iterator->objectId);
            iterator = bullets_.erase(iterator);
            PlayerAttackHit hit;
            hit.targetObjectId = hitTargetId;
            hit.damage = bulletDamage;
            hits.push_back(hit);
            RegisterHit();
            continue;
        }

        ++iterator;
    }

    return hits;
}

void PlayerBulletManager::RegisterHit() {
    ++hitCountTowardUltimate_;

    if (hitCountTowardUltimate_ >= kHitsPerUltimateCharge) {
        hitCountTowardUltimate_ -= kHitsPerUltimateCharge;
        ++ultimateChargeCount_;
    }
}

void PlayerBulletManager::Clear() {
    if (scene_) {
        for (const Bullet& bullet : bullets_) {
            scene_->RemoveObject(bullet.objectId);
        }
    }

    bullets_.clear();
    fireTimer_ = 0.0f;
    ultimateWaveTimer_ = 0.0f;
    hitCountTowardUltimate_ = 0;
    ultimateChargeCount_ = 0;
    ultimateWavesRemaining_ = 0;
}
