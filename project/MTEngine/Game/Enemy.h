#pragma once

#include <cmath>
#include <cstdint>
#include <vector>

#include "MTEngine/Engine/Math/Vector.h"
#include "MTEngine/Engine/Scene/Scene.h"
#include "MTEngine/Engine/Scene/SceneObject.h"

class Enemy {
public:
    bool Initialize(MTEngine::Scene& scene) {
        scene_ = &scene;
        objectId_ = 0;
        bullets_.clear();
        state_ = State::Moving;
        stateTimer_ = kFirstAttackDelay;
        movementTime_ = 0.0f;
        nextAttack_ = AttackType::SpreadShot;
        chargeDirectionX_ = 0.0f;
        chargeDirectionZ_ = 0.0f;

        for (const MTEngine::SceneObject& object :
             scene.GetObjects()) {
            if (object.name == "Enemy") {
                objectId_ = object.id;
                return true;
            }
        }

        return false;
    }

    // 攻撃状態を進め、敵弾がプレイヤーに当たった場合はtrueを返す。
    bool Update(
        float deltaTime,
        const MTEngine::Vector3& playerPosition) {

        MTEngine::SceneObject* enemyObject = GetSceneObject();
        if (!enemyObject) {
            return false;
        }

        stateTimer_ -= deltaTime;

        switch (state_) {
        case State::Moving:
            UpdateMovement(
                *enemyObject,
                playerPosition,
                deltaTime);

            if (stateTimer_ <= 0.0f) {
                BeginNextAttack(
                    enemyObject->transform.translate,
                    playerPosition);
            }
            break;

        case State::SpreadShot:
            if (stateTimer_ <= 0.0f) {
                BeginMoving();
            }
            break;

        case State::ChargeWindup:
            FacePlayer(*enemyObject, playerPosition);

            if (stateTimer_ <= 0.0f) {
                BeginCharge(
                    enemyObject->transform.translate,
                    playerPosition);
            }
            break;

        case State::Charging:
            enemyObject->transform.translate.x +=
                chargeDirectionX_ * kChargeSpeed * deltaTime;
            enemyObject->transform.translate.z +=
                chargeDirectionZ_ * kChargeSpeed * deltaTime;

            if (stateTimer_ <= 0.0f) {
                BeginMoving();
            }
            break;
        }

        return UpdateBullets(deltaTime, playerPosition);
    }

    void TakeDamage(int damage) {
        if (damage <= 0 || IsDead()) {
            return;
        }

        MTEngine::SceneObject* enemyObject = GetSceneObject();

        if (!enemyObject) {
            return;
        }

        enemyObject->hp -= damage;
        if (enemyObject->hp > 0) {
            return;
        }

        enemyObject->hp = 0;
        ClearBullets();
        scene_->RemoveObject(objectId_);
    }

    bool IsDead() const {
        const MTEngine::SceneObject* enemyObject =
            GetSceneObject();

        if (!enemyObject) {
            return true;
        }

        return enemyObject->hp <= 0;
    }

    bool IsTouchingPlayer(
        const MTEngine::SceneObject& player) const {
        const MTEngine::SceneObject* enemyObject =
            GetSceneObject();

        if (!enemyObject) {
            return false;
        }

        const float differenceX =
            player.transform.translate.x -
            enemyObject->transform.translate.x;
        const float differenceZ =
            player.transform.translate.z -
            enemyObject->transform.translate.z;
        const float distanceSquared =
            differenceX * differenceX +
            differenceZ * differenceZ;

        return distanceSquared <=
            kPlayerCollisionRadius *
            kPlayerCollisionRadius;
    }

    const MTEngine::SceneObject* GetSceneObject() const {
        if (!scene_ || objectId_ == 0) {
            return nullptr;
        }

        return scene_->FindObject(objectId_);
    }

    MTEngine::SceneObject* GetSceneObject() {
        if (!scene_ || objectId_ == 0) {
            return nullptr;
        }

        return scene_->FindObject(objectId_);
    }

private:
    enum class State {
        Moving,
        SpreadShot,
        ChargeWindup,
        Charging
    };

    enum class AttackType {
        SpreadShot,
        Charge
    };

    struct Bullet {
        uint64_t objectId = 0;
        float directionX = 0.0f;
        float directionZ = 0.0f;
        float remainingLife = 0.0f;
    };

    void BeginNextAttack(
        MTEngine::Vector3 enemyPosition,
        const MTEngine::Vector3& playerPosition) {

        if (nextAttack_ == AttackType::SpreadShot) {
            state_ = State::SpreadShot;
            stateTimer_ = kSpreadShotDuration;
            FireSpreadShot(enemyPosition, playerPosition);
            nextAttack_ = AttackType::Charge;
            return;
        }

        state_ = State::ChargeWindup;
        stateTimer_ = kChargeWindupDuration;
        nextAttack_ = AttackType::SpreadShot;
    }

    void BeginMoving() {
        state_ = State::Moving;
        stateTimer_ = kMoveDuration;
    }

    void BeginCharge(
        const MTEngine::Vector3& enemyPosition,
        const MTEngine::Vector3& playerPosition) {

        chargeDirectionX_ =
            playerPosition.x - enemyPosition.x;
        chargeDirectionZ_ =
            playerPosition.z - enemyPosition.z;

        const float length = std::sqrt(
            chargeDirectionX_ * chargeDirectionX_ +
            chargeDirectionZ_ * chargeDirectionZ_);

        if (length > 0.001f) {
            chargeDirectionX_ /= length;
            chargeDirectionZ_ /= length;
        } else {
            chargeDirectionX_ = 0.0f;
            chargeDirectionZ_ = 1.0f;
        }

        state_ = State::Charging;
        stateTimer_ = kChargeDuration;
    }

    void UpdateMovement(
        MTEngine::SceneObject& enemyObject,
        const MTEngine::Vector3& playerPosition,
        float deltaTime) {

        movementTime_ += deltaTime;

        const float differenceX =
            playerPosition.x - enemyObject.transform.translate.x;
        const float differenceZ =
            playerPosition.z - enemyObject.transform.translate.z;
        const float distance = std::sqrt(
            differenceX * differenceX +
            differenceZ * differenceZ);

        float directionX = 0.0f;
        float directionZ = 0.0f;

        if (distance > 0.001f) {
            const float towardX = differenceX / distance;
            const float towardZ = differenceZ / distance;

            // プレイヤーの周囲を横切りつつ、距離を保つ。
            directionX = towardZ;
            directionZ = -towardX;

            if (distance > kPreferredDistance) {
                directionX += towardX * kDistanceCorrection;
                directionZ += towardZ * kDistanceCorrection;
            }

            if (distance < kMinimumDistance) {
                directionX -= towardX * kDistanceCorrection;
                directionZ -= towardZ * kDistanceCorrection;
            }
        }

        directionX += std::sin(movementTime_ * 1.7f) * 0.25f;
        directionZ += std::cos(movementTime_ * 1.3f) * 0.25f;

        const float directionLength = std::sqrt(
            directionX * directionX +
            directionZ * directionZ);

        if (directionLength <= 0.001f) {
            return;
        }

        directionX /= directionLength;
        directionZ /= directionLength;

        enemyObject.transform.translate.x +=
            directionX * kMoveSpeed * deltaTime;
        enemyObject.transform.translate.z +=
            directionZ * kMoveSpeed * deltaTime;
        enemyObject.transform.rotate.y =
            std::atan2(directionX, directionZ);
    }

    void FacePlayer(
        MTEngine::SceneObject& enemyObject,
        const MTEngine::Vector3& playerPosition) const {

        const float differenceX =
            playerPosition.x - enemyObject.transform.translate.x;
        const float differenceZ =
            playerPosition.z - enemyObject.transform.translate.z;

        if (differenceX * differenceX +
            differenceZ * differenceZ <= 0.001f) {
            return;
        }

        enemyObject.transform.rotate.y =
            std::atan2(differenceX, differenceZ);
    }

    void FireSpreadShot(
        const MTEngine::Vector3& enemyPosition,
        const MTEngine::Vector3& playerPosition) {

        float baseDirectionX =
            playerPosition.x - enemyPosition.x;
        float baseDirectionZ =
            playerPosition.z - enemyPosition.z;
        const float directionLength = std::sqrt(
            baseDirectionX * baseDirectionX +
            baseDirectionZ * baseDirectionZ);

        if (directionLength <= 0.001f) {
            return;
        }

        baseDirectionX /= directionLength;
        baseDirectionZ /= directionLength;

        CreateBullet(
            enemyPosition,
            baseDirectionX,
            baseDirectionZ);

        const float cosine = std::cos(kSpreadAngle);
        const float sine = std::sin(kSpreadAngle);

        CreateBullet(
            enemyPosition,
            baseDirectionX * cosine - baseDirectionZ * sine,
            baseDirectionX * sine + baseDirectionZ * cosine);
        CreateBullet(
            enemyPosition,
            baseDirectionX * cosine + baseDirectionZ * sine,
            -baseDirectionX * sine + baseDirectionZ * cosine);
    }

    void CreateBullet(
        const MTEngine::Vector3& enemyPosition,
        float directionX,
        float directionZ) {

        if (!scene_) {
            return;
        }

        const uint64_t bulletObjectId = scene_->CreateObject(
            "EnemyBullet",
            "MTEngine/Assets/Resources/block/block.obj");
        MTEngine::SceneObject* bulletObject =
            scene_->FindObject(bulletObjectId);

        if (!bulletObject) {
            return;
        }

        bulletObject->transform.translate = enemyPosition;
        bulletObject->transform.translate.x +=
            directionX * kBulletSpawnDistance;
        bulletObject->transform.translate.y += 0.5f;
        bulletObject->transform.translate.z +=
            directionZ * kBulletSpawnDistance;
        bulletObject->transform.scale = {
            kBulletScale,
            kBulletScale,
            kBulletScale
        };

        Bullet bullet;
        bullet.objectId = bulletObjectId;
        bullet.directionX = directionX;
        bullet.directionZ = directionZ;
        bullet.remainingLife = kBulletLifeTime;
        bullets_.push_back(bullet);
    }

    bool UpdateBullets(
        float deltaTime,
        const MTEngine::Vector3& playerPosition) {

        if (!scene_) {
            return false;
        }

        bool didHitPlayer = false;
        auto iterator = bullets_.begin();

        while (iterator != bullets_.end()) {
            MTEngine::SceneObject* bulletObject =
                scene_->FindObject(iterator->objectId);
            iterator->remainingLife -= deltaTime;

            if (!bulletObject ||
                iterator->remainingLife <= 0.0f) {
                scene_->RemoveObject(iterator->objectId);
                iterator = bullets_.erase(iterator);
                continue;
            }

            bulletObject->transform.translate.x +=
                iterator->directionX * kBulletSpeed * deltaTime;
            bulletObject->transform.translate.z +=
                iterator->directionZ * kBulletSpeed * deltaTime;

            const float differenceX =
                bulletObject->transform.translate.x -
                playerPosition.x;
            const float differenceZ =
                bulletObject->transform.translate.z -
                playerPosition.z;
            const float distanceSquared =
                differenceX * differenceX +
                differenceZ * differenceZ;

            if (distanceSquared <=
                kBulletHitRadius * kBulletHitRadius) {
                scene_->RemoveObject(iterator->objectId);
                iterator = bullets_.erase(iterator);
                didHitPlayer = true;
                continue;
            }

            ++iterator;
        }

        return didHitPlayer;
    }

    void ClearBullets() {
        if (scene_) {
            for (const Bullet& bullet : bullets_) {
                scene_->RemoveObject(bullet.objectId);
            }
        }

        bullets_.clear();
    }

    MTEngine::Scene* scene_ = nullptr;
    uint64_t objectId_ = 0;
    std::vector<Bullet> bullets_;
    State state_ = State::Moving;
    AttackType nextAttack_ = AttackType::SpreadShot;
    float stateTimer_ = 0.0f;
    float movementTime_ = 0.0f;
    float chargeDirectionX_ = 0.0f;
    float chargeDirectionZ_ = 0.0f;

    static constexpr float kPlayerCollisionRadius = 1.0f;
    static constexpr float kFirstAttackDelay = 1.5f;
    static constexpr float kMoveDuration = 2.0f;
    static constexpr float kMoveSpeed = 3.0f;
    static constexpr float kPreferredDistance = 8.0f;
    static constexpr float kMinimumDistance = 5.0f;
    static constexpr float kDistanceCorrection = 0.8f;
    static constexpr float kSpreadShotDuration = 0.7f;
    static constexpr float kSpreadAngle = 0.35f;
    static constexpr float kBulletSpeed = 7.0f;
    static constexpr float kBulletLifeTime = 4.0f;
    static constexpr float kBulletSpawnDistance = 1.2f;
    static constexpr float kBulletScale = 0.3f;
    static constexpr float kBulletHitRadius = 0.65f;
    static constexpr float kChargeWindupDuration = 0.6f;
    static constexpr float kChargeDuration = 0.65f;
    static constexpr float kChargeSpeed = 14.0f;
};
