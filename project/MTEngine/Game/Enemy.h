#pragma once

#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

#include "MTEngine/Engine/Math/Vector.h"
#include "MTEngine/Engine/Scene/Scene.h"
#include "MTEngine/Engine/Scene/SceneObject.h"

class Enemy {
public:
    bool Initialize(MTEngine::Scene& scene) {
        scene_ = &scene;
        objectId_ = 0;
        maxHp_ = 1;
        bullets_.clear();
        minions_.clear();
        meteors_.clear();
        state_ = State::Moving;
        stateTimer_ = kFirstAttackDelay;
        ultimateTimer_ = kUltimateInterval;
        outerMinionSpawnTimer_ = kOuterMinionSpawnInterval;
        movementTime_ = 0.0f;
        attackDirectionX_ = 0.0f;
        attackDirectionZ_ = 1.0f;
        didMeteorImpactThisFrame_ = false;
        didFireProjectile_ = false;

        for (const MTEngine::SceneObject& object : scene.GetObjects()) {
            if (object.name == "Enemy") {
                objectId_ = object.id;
                if (object.hp > 0) {
                    maxHp_ = object.hp;
                }
                break;
            }
        }

        if (objectId_ == 0) {
            return false;
        }

        InitializeMeteorPool();
        return true;
    }

    // 攻撃状態を進め、いずれかの攻撃がプレイヤーに
    // 当たった場合はtrueを返す。
    bool Update(
        float deltaTime,
        const MTEngine::Vector3& playerPosition) {

        didMeteorImpactThisFrame_ = false;

        MTEngine::SceneObject* enemyObject = GetSceneObject();
        if (!enemyObject) {
            return false;
        }

        stateTimer_ -= deltaTime;
        ultimateTimer_ -= deltaTime;
        outerMinionSpawnTimer_ -= deltaTime;

        if (outerMinionSpawnTimer_ <= 0.0f) {
            SpawnOuterMinions();
            outerMinionSpawnTimer_ = kOuterMinionSpawnInterval;
        }

        if (ultimateTimer_ <= 0.0f && !IsUsingUltimate()) {
            BeginMeteor();
            ultimateTimer_ = kUltimateInterval;
        }

        switch (state_) {
        case State::Moving:
            UpdateMovement(*enemyObject, playerPosition, deltaTime);

            if (stateTimer_ <= 0.0f) {
                BeginRandomAttack(
                    enemyObject->transform.translate,
                    playerPosition);
            }
            break;

        case State::Projectile:
        case State::Summoning:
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
                attackDirectionX_ * kChargeSpeed * deltaTime;
            enemyObject->transform.translate.z +=
                attackDirectionZ_ * kChargeSpeed * deltaTime;

            if (StopChargeAtFieldEdge(*enemyObject)) {
                BeginMoving();
                break;
            }

            if (stateTimer_ <= 0.0f) {
                BeginMoving();
            }
            break;

        case State::MeteorFalling:
            if (stateTimer_ <= 0.0f || !HasActiveMeteors()) {
                RemoveMeteors();
                BeginMoving();
            }
            break;
        }

        // 通常時は攻撃中も含めてプレイヤーを向き続ける。
        // 突進中だけは進行方向と見た目がずれないよう回転を固定する。
        if (state_ != State::Charging) {
            FacePlayer(*enemyObject, playerPosition);
        }

        bool didHitPlayer = UpdateBullets(deltaTime, playerPosition);

        if (UpdateMinions(deltaTime, playerPosition)) {
            didHitPlayer = true;
        }

        if (UpdateMeteors(deltaTime, playerPosition)) {
            didHitPlayer = true;
        }

        return didHitPlayer;
    }

    bool DidMeteorImpactThisFrame() const {
        return didMeteorImpactThisFrame_;
    }

    bool ConsumeProjectileFired() {
        const bool didFireProjectile = didFireProjectile_;
        didFireProjectile_ = false;
        return didFireProjectile;
    }

    bool IsCharging() const {
        return state_ == State::Charging;
    }

    bool ConsumeMeteorImpacted() {
        const bool didMeteorImpact = didMeteorImpactThisFrame_;
        didMeteorImpactThisFrame_ = false;
        return didMeteorImpact;
    }

    void TakeDamage(int damage) {
        TakeDamage(objectId_, damage);
    }

    void TakeDamage(uint64_t targetObjectId, int damage) {
        if (damage <= 0 || IsDead()) {
            return;
        }

        if (targetObjectId != objectId_) {
            auto iterator = minions_.begin();

            while (iterator != minions_.end()) {
                if (iterator->objectId != targetObjectId) {
                    ++iterator;
                    continue;
                }

                MTEngine::SceneObject* minionObject =
                    scene_->FindObject(iterator->objectId);

                if (!minionObject) {
                    minions_.erase(iterator);
                    return;
                }

                minionObject->hp -= damage;

                if (minionObject->hp > 0) {
                    return;
                }

                minionObject->hp = 0;
                scene_->RemoveObject(iterator->objectId);
                minions_.erase(iterator);
                return;
            }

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
        ClearAttackObjects();
        scene_->RemoveObject(objectId_);
    }

    std::vector<uint64_t> GetAttackTargetIds() const {
        std::vector<uint64_t> targetIds;

        const MTEngine::SceneObject* enemyObject = GetSceneObject();
        if (enemyObject && enemyObject->hp > 0) {
            targetIds.push_back(objectId_);
        }

        if (!scene_) {
            return targetIds;
        }

        for (const Minion& minion : minions_) {
            const MTEngine::SceneObject* minionObject =
                scene_->FindObject(minion.objectId);

            if (minionObject && minionObject->hp > 0) {
                targetIds.push_back(minion.objectId);
            }
        }

        return targetIds;
    }

    const MTEngine::SceneObject* GetAttackTarget(
        uint64_t targetObjectId) const {

        if (!scene_ || targetObjectId == 0) {
            return nullptr;
        }

        const MTEngine::SceneObject* targetObject =
            scene_->FindObject(targetObjectId);

        if (!targetObject || targetObject->hp <= 0) {
            return nullptr;
        }

        if (targetObjectId == objectId_) {
            return targetObject;
        }

        for (const Minion& minion : minions_) {
            if (minion.objectId == targetObjectId) {
                return targetObject;
            }
        }

        return nullptr;
    }

    float GetAttackTargetCollisionRadius(
        uint64_t targetObjectId) const {

        const MTEngine::SceneObject* targetObject =
            GetAttackTarget(targetObjectId);

        if (!targetObject) {
            return 0.0f;
        }

        if (targetObjectId == objectId_) {
            return CalculateCollisionRadius(*targetObject);
        }

        return kMinionCollisionRadius;
    }

    bool IsDead() const {
        const MTEngine::SceneObject* enemyObject = GetSceneObject();
        if (!enemyObject) {
            return true;
        }

        return enemyObject->hp <= 0;
    }

    float GetCollisionRadius() const {
        const MTEngine::SceneObject* enemyObject = GetSceneObject();
        if (!enemyObject) {
            return 0.0f;
        }

        return CalculateCollisionRadius(*enemyObject);
    }

    float GetHealthRate() const {
        const MTEngine::SceneObject* enemyObject = GetSceneObject();

        if (!enemyObject || maxHp_ <= 0) {
            return 0.0f;
        }

        float healthRate =
            static_cast<float>(enemyObject->hp) /
            static_cast<float>(maxHp_);

        if (healthRate < 0.0f) {
            healthRate = 0.0f;
        }

        if (healthRate > 1.0f) {
            healthRate = 1.0f;
        }

        return healthRate;
    }

    bool IsTouchingPlayer(
        const MTEngine::SceneObject& player) const {
        const MTEngine::SceneObject* enemyObject = GetSceneObject();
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
        const float collisionRadius =
            CalculateCollisionRadius(*enemyObject) +
            kPlayerCollisionRadius;

        return distanceSquared <=
            collisionRadius * collisionRadius;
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
        Projectile,
        Summoning,
        ChargeWindup,
        Charging,
        MeteorFalling
    };

    enum class NormalAttack {
        Charge,
        Projectile,
        Summon
    };

    struct Bullet {
        uint64_t objectId = 0;
        float directionX = 0.0f;
        float directionZ = 0.0f;
        float remainingLife = 0.0f;
    };

    struct Minion {
        uint64_t objectId = 0;
    };

    struct Meteor {
        uint64_t objectId = 0;
        uint64_t damageIndicatorObjectId = 0;
        uint64_t countdownRingObjectId = 0;
        uint64_t impactFlashObjectId = 0;
        float startHeight = 0.0f;
        float impactTimer = 0.0f;
        bool isActive = false;
        bool isImpacting = false;
    };

    bool IsUsingUltimate() const {
        return state_ == State::MeteorFalling;
    }

    void BeginRandomAttack(
        MTEngine::Vector3 enemyPosition,
        const MTEngine::Vector3& playerPosition) {

        std::uniform_int_distribution<int> distribution(0, 2);
        const int attackIndex = distribution(randomEngine_);
        const NormalAttack attack =
            static_cast<NormalAttack>(attackIndex);

        switch (attack) {
        case NormalAttack::Charge:
            state_ = State::ChargeWindup;
            stateTimer_ = kChargeWindupDuration;
            break;

        case NormalAttack::Projectile:
            state_ = State::Projectile;
            stateTimer_ = kProjectileRecoveryDuration;
            FireProjectileBurst(enemyPosition, playerPosition);
            break;

        case NormalAttack::Summon:
            state_ = State::Summoning;
            stateTimer_ = kSummonRecoveryDuration;
            SummonMinions(enemyPosition);
            break;
        }
    }

    void BeginMoving() {
        state_ = State::Moving;
        stateTimer_ = kMoveDuration;
    }

    void BeginCharge(
        const MTEngine::Vector3& enemyPosition,
        const MTEngine::Vector3& playerPosition) {

        SetAttackDirection(enemyPosition, playerPosition);
        state_ = State::Charging;
        stateTimer_ = kChargeDuration;
    }

    void BeginMeteor() {
        RemoveMeteors();

        float fieldCenterX = 0.0f;
        float fieldCenterZ = 0.0f;
        float fieldHalfWidth = kMeteorFallbackFieldHalfSize;
        float fieldHalfDepth = kMeteorFallbackFieldHalfSize;

        if (scene_) {
            for (const MTEngine::SceneObject& object :
                 scene_->GetObjects()) {
                if (object.name == "Field" ||
                    object.name == "Feild") {
                    fieldCenterX = object.transform.translate.x;
                    fieldCenterZ = object.transform.translate.z;
                    fieldHalfWidth = std::abs(object.transform.scale.x);
                    fieldHalfDepth = std::abs(object.transform.scale.y);
                    break;
                }
            }
        }

        const float minimumX =
            fieldCenterX - fieldHalfWidth + kMeteorFieldMargin;
        const float maximumX =
            fieldCenterX + fieldHalfWidth - kMeteorFieldMargin;
        const float minimumZ =
            fieldCenterZ - fieldHalfDepth + kMeteorFieldMargin;
        const float maximumZ =
            fieldCenterZ + fieldHalfDepth - kMeteorFieldMargin;

        std::uniform_real_distribution<float> positionX(
            minimumX,
            maximumX);
        std::uniform_real_distribution<float> positionZ(
            minimumZ,
            maximumZ);
        std::uniform_real_distribution<float> spawnHeight(
            kMeteorMinimumSpawnHeight,
            kMeteorMaximumSpawnHeight);

        std::vector<MTEngine::Vector3> spawnPositions;
        const float minimumSeparation =
            kMeteorHitRadius * 2.0f + kMeteorSeparationPadding;
        const float minimumSeparationSquared =
            minimumSeparation * minimumSeparation;

        for (int layoutAttempt = 0;
             layoutAttempt < kMeteorLayoutAttempts;
             ++layoutAttempt) {
            spawnPositions.clear();

            for (int index = 0; index < kMeteorCount; ++index) {
                bool wasPositionFound = false;

                for (int positionAttempt = 0;
                     positionAttempt < kMeteorPositionAttempts;
                     ++positionAttempt) {
                    MTEngine::Vector3 candidate{};
                    candidate.x = positionX(randomEngine_);
                    candidate.z = positionZ(randomEngine_);

                    bool doesOverlap = false;
                    for (const MTEngine::Vector3& position :
                         spawnPositions) {
                        const float differenceX =
                            candidate.x - position.x;
                        const float differenceZ =
                            candidate.z - position.z;
                        const float distanceSquared =
                            differenceX * differenceX +
                            differenceZ * differenceZ;

                        if (distanceSquared <
                            minimumSeparationSquared) {
                            doesOverlap = true;
                            break;
                        }
                    }

                    if (!doesOverlap) {
                        spawnPositions.push_back(candidate);
                        wasPositionFound = true;
                        break;
                    }
                }

                if (!wasPositionFound) {
                    break;
                }
            }

            if (spawnPositions.size() == kMeteorCount) {
                break;
            }
        }

        if (spawnPositions.size() != kMeteorCount) {
            spawnPositions.clear();

            for (int row = 0; row < kMeteorFallbackRows; ++row) {
                const float rowRate =
                    static_cast<float>(row) /
                    static_cast<float>(kMeteorFallbackRows - 1);

                for (int column = 0;
                     column < kMeteorFallbackColumns;
                     ++column) {
                    const float columnRate =
                        static_cast<float>(column) /
                        static_cast<float>(
                            kMeteorFallbackColumns - 1);
                    MTEngine::Vector3 position{};
                    position.x = minimumX +
                        (maximumX - minimumX) * columnRate;
                    position.z = minimumZ +
                        (maximumZ - minimumZ) * rowRate;
                    spawnPositions.push_back(position);

                    if (spawnPositions.size() == kMeteorCount) {
                        break;
                    }
                }

                if (spawnPositions.size() == kMeteorCount) {
                    break;
                }
            }
        }

        for (size_t index = 0;
             index < spawnPositions.size() && index < meteors_.size();
             ++index) {
            ActivateMeteor(
                meteors_[index],
                spawnPositions[index].x,
                spawnPositions[index].z,
                spawnHeight(randomEngine_));
        }

        state_ = State::MeteorFalling;
        stateTimer_ = kMeteorAttackDuration;
    }

    void InitializeMeteorPool() {
        if (!scene_) {
            return;
        }

        meteors_.reserve(kMeteorCount);

        for (int index = 0; index < kMeteorCount; ++index) {
            Meteor meteor;
            meteor.objectId = scene_->CreateObject(
                "Meteor",
                "MTEngine/Assets/Resources/meteor/volcanic_meteor.obj");
            meteor.damageIndicatorObjectId = scene_->CreateObject(
                "MeteorDamageIndicator",
                "MTEngine/Assets/Resources/meteor/meteor_damage_indicator.obj");
            meteor.countdownRingObjectId = scene_->CreateObject(
                "MeteorCountdownRing",
                "MTEngine/Assets/Resources/meteor/meteor_countdown_ring.obj");
            meteor.impactFlashObjectId = scene_->CreateObject(
                "MeteorImpactFlash",
                "MTEngine/Assets/Resources/meteor/meteor_impact_flash.obj");
            meteors_.push_back(meteor);
            DeactivateMeteor(meteors_.back());
        }
    }

    void ActivateMeteor(
        Meteor& meteor,
        float positionX,
        float positionZ,
        float height) {

        if (!scene_) {
            return;
        }

        MTEngine::SceneObject* meteorObject =
            scene_->FindObject(meteor.objectId);
        MTEngine::SceneObject* damageIndicatorObject =
            scene_->FindObject(meteor.damageIndicatorObjectId);
        MTEngine::SceneObject* countdownRingObject =
            scene_->FindObject(meteor.countdownRingObjectId);
        MTEngine::SceneObject* impactFlashObject =
            scene_->FindObject(meteor.impactFlashObjectId);

        if (!meteorObject ||
            !damageIndicatorObject ||
            !countdownRingObject ||
            !impactFlashObject) {
            meteor.isActive = false;
            return;
        }

        meteorObject->transform.translate = {
            positionX,
            height,
            positionZ
        };
        meteorObject->transform.rotate = {};
        meteorObject->transform.scale = {
            kMeteorScale,
            kMeteorScale,
            kMeteorScale
        };

        damageIndicatorObject->transform.translate = {
            positionX,
            kMeteorDamageIndicatorGroundHeight,
            positionZ
        };
        damageIndicatorObject->transform.rotate = {
            kMeteorIndicatorGroundRotation,
            0.0f,
            0.0f
        };
        damageIndicatorObject->transform.scale = {
            kMeteorHitRadius,
            kMeteorHitRadius,
            1.0f
        };

        countdownRingObject->transform.translate = {
            positionX,
            kMeteorCountdownRingGroundHeight,
            positionZ
        };
        countdownRingObject->transform.rotate = {
            kMeteorIndicatorGroundRotation,
            0.0f,
            0.0f
        };
        countdownRingObject->transform.scale = {
            kMeteorCountdownRingMinimumScale,
            kMeteorCountdownRingMinimumScale,
            1.0f
        };

        impactFlashObject->transform.translate = {
            positionX,
            kMeteorImpactFlashGroundHeight,
            positionZ
        };
        impactFlashObject->transform.rotate = {
            kMeteorIndicatorGroundRotation,
            0.0f,
            0.0f
        };
        impactFlashObject->transform.scale = {};

        meteor.startHeight = height;
        meteor.impactTimer = 0.0f;
        meteor.isActive = true;
        meteor.isImpacting = false;
    }

    void DeactivateMeteor(Meteor& meteor) {
        meteor.isActive = false;
        meteor.startHeight = 0.0f;
        meteor.impactTimer = 0.0f;
        meteor.isImpacting = false;

        if (!scene_) {
            return;
        }

        MTEngine::SceneObject* meteorObject =
            scene_->FindObject(meteor.objectId);
        if (meteorObject) {
            meteorObject->transform.translate = {
                0.0f,
                kMeteorPoolHiddenHeight,
                0.0f
            };
            meteorObject->transform.scale = {};
        }

        MTEngine::SceneObject* damageIndicatorObject =
            scene_->FindObject(meteor.damageIndicatorObjectId);
        if (damageIndicatorObject) {
            damageIndicatorObject->transform.translate = {
                0.0f,
                kMeteorPoolHiddenHeight,
                0.0f
            };
            damageIndicatorObject->transform.scale = {};
        }

        MTEngine::SceneObject* countdownRingObject =
            scene_->FindObject(meteor.countdownRingObjectId);
        if (countdownRingObject) {
            countdownRingObject->transform.translate = {
                0.0f,
                kMeteorPoolHiddenHeight,
                0.0f
            };
            countdownRingObject->transform.scale = {};
        }

        MTEngine::SceneObject* impactFlashObject =
            scene_->FindObject(meteor.impactFlashObjectId);
        if (impactFlashObject) {
            impactFlashObject->transform.translate = {
                0.0f,
                kMeteorPoolHiddenHeight,
                0.0f
            };
            impactFlashObject->transform.scale = {};
        }
    }

    bool HasActiveMeteors() const {
        for (const Meteor& meteor : meteors_) {
            if (meteor.isActive) {
                return true;
            }
        }

        return false;
    }

    void DestroyMeteorPool() {
        if (scene_) {
            for (const Meteor& meteor : meteors_) {
                scene_->RemoveObject(meteor.objectId);
                scene_->RemoveObject(
                    meteor.damageIndicatorObjectId);
                scene_->RemoveObject(meteor.countdownRingObjectId);
                scene_->RemoveObject(meteor.impactFlashObjectId);
            }
        }

        meteors_.clear();
    }

    void SetAttackDirection(
        const MTEngine::Vector3& enemyPosition,
        const MTEngine::Vector3& playerPosition) {

        attackDirectionX_ = playerPosition.x - enemyPosition.x;
        attackDirectionZ_ = playerPosition.z - enemyPosition.z;

        const float length = std::sqrt(
            attackDirectionX_ * attackDirectionX_ +
            attackDirectionZ_ * attackDirectionZ_);

        if (length > 0.001f) {
            attackDirectionX_ /= length;
            attackDirectionZ_ /= length;
        } else {
            attackDirectionX_ = 0.0f;
            attackDirectionZ_ = 1.0f;
        }
    }

    bool StopChargeAtFieldEdge(
        MTEngine::SceneObject& enemyObject) const {

        if (!scene_) {
            return false;
        }

        const MTEngine::SceneObject* field = nullptr;
        for (const MTEngine::SceneObject& object :
             scene_->GetObjects()) {
            if (object.name == "Field" ||
                object.name == "Feild") {
                field = &object;
                break;
            }
        }

        if (!field) {
            return false;
        }

        const float collisionRadius =
            CalculateCollisionRadius(enemyObject);
        const float halfWidth =
            std::abs(field->transform.scale.x) -
            collisionRadius;
        const float halfDepth =
            std::abs(field->transform.scale.y) -
            collisionRadius;

        if (halfWidth <= 0.0f || halfDepth <= 0.0f) {
            return false;
        }

        const float minimumX =
            field->transform.translate.x - halfWidth;
        const float maximumX =
            field->transform.translate.x + halfWidth;
        const float minimumZ =
            field->transform.translate.z - halfDepth;
        const float maximumZ =
            field->transform.translate.z + halfDepth;
        bool didHitWall = false;

        if (enemyObject.transform.translate.x < minimumX) {
            enemyObject.transform.translate.x = minimumX;
            didHitWall = true;
        }

        if (enemyObject.transform.translate.x > maximumX) {
            enemyObject.transform.translate.x = maximumX;
            didHitWall = true;
        }

        if (enemyObject.transform.translate.z < minimumZ) {
            enemyObject.transform.translate.z = minimumZ;
            didHitWall = true;
        }

        if (enemyObject.transform.translate.z > maximumZ) {
            enemyObject.transform.translate.z = maximumZ;
            didHitWall = true;
        }

        return didHitWall;
    }

    float CalculateCollisionRadius(
        const MTEngine::SceneObject& enemyObject) const {

        const float scaleX =
            std::abs(enemyObject.transform.scale.x);
        const float scaleZ =
            std::abs(enemyObject.transform.scale.z);
        float largestHorizontalScale = scaleX;

        if (scaleZ > largestHorizontalScale) {
            largestHorizontalScale = scaleZ;
        }

        return kModelCollisionRadius * largestHorizontalScale;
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
            directionX * directionX + directionZ * directionZ);

        if (directionLength <= 0.001f) {
            return;
        }

        directionX /= directionLength;
        directionZ /= directionLength;

        enemyObject.transform.translate.x +=
            directionX * kMoveSpeed * deltaTime;
        enemyObject.transform.translate.z +=
            directionZ * kMoveSpeed * deltaTime;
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
            std::atan2(-differenceX, differenceZ);
    }

    void FireProjectileBurst(
        MTEngine::Vector3 enemyPosition,
        const MTEngine::Vector3& playerPosition) {

        float baseDirectionX = playerPosition.x - enemyPosition.x;
        float baseDirectionZ = playerPosition.z - enemyPosition.z;
        const float directionLength = std::sqrt(
            baseDirectionX * baseDirectionX +
            baseDirectionZ * baseDirectionZ);

        if (directionLength <= 0.001f) {
            return;
        }

        didFireProjectile_ = true;

        baseDirectionX /= directionLength;
        baseDirectionZ /= directionLength;

        const int bulletCount = GetScaledAttackCount();

        for (int index = 0; index < bulletCount; ++index) {
            const float angleRate =
                static_cast<float>(index) /
                static_cast<float>(bulletCount - 1);
            const float angle =
                -kProjectileSpreadAngle +
                kProjectileSpreadAngle * 2.0f * angleRate;
            const float cosine = std::cos(angle);
            const float sine = std::sin(angle);

            CreateBullet(
                enemyPosition,
                baseDirectionX * cosine - baseDirectionZ * sine,
                baseDirectionX * sine + baseDirectionZ * cosine);
        }
    }

    void CreateBullet(
        MTEngine::Vector3 enemyPosition,
        float directionX,
        float directionZ) {

        if (!scene_) {
            return;
        }

        const uint64_t bulletObjectId = scene_->CreateObject(
            "EnemyBullet",
            "MTEngine/Assets/Resources/projectile/boss_energy_bullet.obj");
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

    void SummonMinions(MTEngine::Vector3 enemyPosition) {
        int minionCount = GetScaledAttackCount();
        const int availableCount =
            kMinionMaximumCount -
            static_cast<int>(minions_.size());

        if (minionCount > availableCount) {
            minionCount = availableCount;
        }

        if (minionCount <= 0) {
            return;
        }

        for (int index = 0; index < minionCount; ++index) {
            const float angle =
                6.283185307f * static_cast<float>(index) /
                static_cast<float>(minionCount);
            CreateMinion(enemyPosition, angle);
        }
    }

    void SpawnOuterMinions() {
        if (!scene_) {
            return;
        }

        int spawnCount = kOuterMinionSpawnCount;
        const int availableCount =
            kMinionMaximumCount -
            static_cast<int>(minions_.size());

        if (spawnCount > availableCount) {
            spawnCount = availableCount;
        }

        if (spawnCount <= 0) {
            return;
        }

        const MTEngine::SceneObject* fieldObject = nullptr;

        for (const MTEngine::SceneObject& object :
             scene_->GetObjects()) {
            if (object.name == "Field" ||
                object.name == "Feild") {
                fieldObject = &object;
                break;
            }
        }

        if (!fieldObject) {
            return;
        }

        const float halfWidth =
            std::abs(fieldObject->transform.scale.x) -
            kOuterMinionFieldMargin;
        const float halfDepth =
            std::abs(fieldObject->transform.scale.y) -
            kOuterMinionFieldMargin;

        if (halfWidth <= 0.0f || halfDepth <= 0.0f) {
            return;
        }

        const MTEngine::Vector3 fieldCenter =
            fieldObject->transform.translate;

        std::uniform_int_distribution<int> sideDistribution(0, 3);
        std::uniform_real_distribution<float> widthDistribution(
            -halfWidth,
            halfWidth);
        std::uniform_real_distribution<float> depthDistribution(
            -halfDepth,
            halfDepth);
        const int firstSide = sideDistribution(randomEngine_);

        for (int index = 0; index < spawnCount; ++index) {
            const int side = (firstSide + index) % 4;
            MTEngine::Vector3 spawnPosition = fieldCenter;

            if (side == 0) {
                spawnPosition.x += widthDistribution(randomEngine_);
                spawnPosition.z += halfDepth;
            } else if (side == 1) {
                spawnPosition.x += halfWidth;
                spawnPosition.z += depthDistribution(randomEngine_);
            } else if (side == 2) {
                spawnPosition.x += widthDistribution(randomEngine_);
                spawnPosition.z -= halfDepth;
            } else {
                spawnPosition.x -= halfWidth;
                spawnPosition.z += depthDistribution(randomEngine_);
            }

            CreateMinionAt(spawnPosition);
        }
    }

    int GetScaledAttackCount() const {
        const MTEngine::SceneObject* enemyObject = GetSceneObject();
        if (!enemyObject || maxHp_ <= 0) {
            return kAttackMinimumCount;
        }

        float healthRate =
            static_cast<float>(enemyObject->hp) /
            static_cast<float>(maxHp_);

        if (healthRate < 0.0f) {
            healthRate = 0.0f;
        }

        if (healthRate > 1.0f) {
            healthRate = 1.0f;
        }

        const float damageRate = 1.0f - healthRate;
        const int increaseRange =
            kAttackMaximumCount - kAttackMinimumCount + 1;
        int attackCount =
            kAttackMinimumCount +
            static_cast<int>(damageRate * increaseRange);

        if (attackCount > kAttackMaximumCount) {
            attackCount = kAttackMaximumCount;
        }

        return attackCount;
    }

    void CreateMinion(
        MTEngine::Vector3 enemyPosition,
        float angle) {

        enemyPosition.x +=
            std::sin(angle) * kMinionSpawnDistance;
        enemyPosition.z +=
            std::cos(angle) * kMinionSpawnDistance;

        CreateMinionAt(enemyPosition);
    }

    void CreateMinionAt(
        const MTEngine::Vector3& spawnPosition) {

        if (!scene_) {
            return;
        }

        const uint64_t minionObjectId = scene_->CreateObject(
            "EnemyMinion",
            "MTEngine/Assets/Resources/minion/cinder_coreling.obj");
        MTEngine::SceneObject* minionObject =
            scene_->FindObject(minionObjectId);

        if (!minionObject) {
            return;
        }

        minionObject->transform.translate = spawnPosition;
        minionObject->transform.scale = {
            kMinionScale,
            kMinionScale,
            kMinionScale
        };
        minionObject->hp = kMinionHp;

        Minion minion;
        minion.objectId = minionObjectId;
        minions_.push_back(minion);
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

            if (!bulletObject || iterator->remainingLife <= 0.0f) {
                scene_->RemoveObject(iterator->objectId);
                iterator = bullets_.erase(iterator);
                continue;
            }

            bulletObject->transform.translate.x +=
                iterator->directionX * kBulletSpeed * deltaTime;
            bulletObject->transform.translate.z +=
                iterator->directionZ * kBulletSpeed * deltaTime;

            const float differenceX =
                bulletObject->transform.translate.x - playerPosition.x;
            const float differenceZ =
                bulletObject->transform.translate.z - playerPosition.z;
            const float distanceSquared =
                differenceX * differenceX + differenceZ * differenceZ;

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

    bool UpdateMinions(
        float deltaTime,
        const MTEngine::Vector3& playerPosition) {

        if (!scene_) {
            return false;
        }

        bool didHitPlayer = false;
        auto iterator = minions_.begin();

        while (iterator != minions_.end()) {
            MTEngine::SceneObject* minionObject =
                scene_->FindObject(iterator->objectId);

            if (!minionObject || minionObject->hp <= 0) {
                if (minionObject) {
                    scene_->RemoveObject(iterator->objectId);
                }
                iterator = minions_.erase(iterator);
                continue;
            }

            float differenceX =
                playerPosition.x - minionObject->transform.translate.x;
            float differenceZ =
                playerPosition.z - minionObject->transform.translate.z;
            const float distance = std::sqrt(
                differenceX * differenceX + differenceZ * differenceZ);

            if (distance <= kMinionHitRadius) {
                scene_->RemoveObject(iterator->objectId);
                iterator = minions_.erase(iterator);
                didHitPlayer = true;
                continue;
            }

            if (distance > 0.001f) {
                differenceX /= distance;
                differenceZ /= distance;
                minionObject->transform.translate.x +=
                    differenceX * kMinionSpeed * deltaTime;
                minionObject->transform.translate.z +=
                    differenceZ * kMinionSpeed * deltaTime;
                minionObject->transform.rotate.y =
                    std::atan2(-differenceX, differenceZ);
            }

            ++iterator;
        }

        return didHitPlayer;
    }

    bool UpdateMeteors(
        float deltaTime,
        const MTEngine::Vector3& playerPosition) {

        if (!scene_) {
            return false;
        }

        bool didHitPlayer = false;
        auto iterator = meteors_.begin();

        while (iterator != meteors_.end()) {
            if (!iterator->isActive) {
                ++iterator;
                continue;
            }

            MTEngine::SceneObject* meteorObject =
                scene_->FindObject(iterator->objectId);
            MTEngine::SceneObject* damageIndicatorObject =
                scene_->FindObject(
                    iterator->damageIndicatorObjectId);
            MTEngine::SceneObject* countdownRingObject =
                scene_->FindObject(
                    iterator->countdownRingObjectId);
            MTEngine::SceneObject* impactFlashObject =
                scene_->FindObject(
                    iterator->impactFlashObjectId);

            if (!meteorObject ||
                !damageIndicatorObject ||
                !countdownRingObject ||
                !impactFlashObject) {
                iterator->isActive = false;
                ++iterator;
                continue;
            }

            if (iterator->isImpacting) {
                iterator->impactTimer -= deltaTime;

                if (iterator->impactTimer <= 0.0f) {
                    DeactivateMeteor(*iterator);
                }

                ++iterator;
                continue;
            }

            meteorObject->transform.translate.y -=
                kMeteorFallSpeed * deltaTime;
            meteorObject->transform.rotate.x +=
                kMeteorRotationSpeed * deltaTime;
            meteorObject->transform.rotate.z +=
                kMeteorRotationSpeed * deltaTime;

            const float fallDistance =
                iterator->startHeight - kMeteorGroundHeight;
            float heightRate = 0.0f;

            if (fallDistance > 0.001f) {
                heightRate =
                    (meteorObject->transform.translate.y -
                     kMeteorGroundHeight) /
                    fallDistance;
            }

            if (heightRate < 0.0f) {
                heightRate = 0.0f;
            }

            if (heightRate > 1.0f) {
                heightRate = 1.0f;
            }

            const float fallProgress = 1.0f - heightRate;
            float countdownRingScale =
                kMeteorHitRadius * fallProgress;
            if (countdownRingScale <
                kMeteorCountdownRingMinimumScale) {
                countdownRingScale =
                    kMeteorCountdownRingMinimumScale;
            }
            countdownRingObject->transform.scale = {
                countdownRingScale,
                countdownRingScale,
                1.0f
            };

            if (meteorObject->transform.translate.y >
                kMeteorGroundHeight) {
                ++iterator;
                continue;
            }

            const float differenceX =
                playerPosition.x - meteorObject->transform.translate.x;
            const float differenceZ =
                playerPosition.z - meteorObject->transform.translate.z;
            const float distanceSquared =
                differenceX * differenceX +
                differenceZ * differenceZ;

            if (distanceSquared <=
                kMeteorHitRadius * kMeteorHitRadius) {
                didHitPlayer = true;
            }

            meteorObject->transform.translate.y =
                kMeteorGroundHeight;
            countdownRingObject->transform.scale = {};
            impactFlashObject->transform.scale = {
                kMeteorHitRadius,
                kMeteorHitRadius,
                1.0f
            };
            iterator->isImpacting = true;
            iterator->impactTimer =
                kMeteorImpactHoldDuration;
            didMeteorImpactThisFrame_ = true;
            ++iterator;
        }

        return didHitPlayer;
    }

    void RemoveMeteors() {
        for (Meteor& meteor : meteors_) {
            DeactivateMeteor(meteor);
        }
    }

    void ClearAttackObjects() {
        if (scene_) {
            for (const Bullet& bullet : bullets_) {
                scene_->RemoveObject(bullet.objectId);
            }

            for (const Minion& minion : minions_) {
                scene_->RemoveObject(minion.objectId);
            }
        }

        bullets_.clear();
        minions_.clear();
        DestroyMeteorPool();
    }

    MTEngine::Scene* scene_ = nullptr;
    uint64_t objectId_ = 0;
    int maxHp_ = 1;
    std::vector<Bullet> bullets_;
    std::vector<Minion> minions_;
    std::vector<Meteor> meteors_;
    State state_ = State::Moving;
    std::mt19937 randomEngine_{std::random_device{}()};
    float stateTimer_ = 0.0f;
    float ultimateTimer_ = 0.0f;
    float outerMinionSpawnTimer_ = 0.0f;
    float movementTime_ = 0.0f;
    float attackDirectionX_ = 0.0f;
    float attackDirectionZ_ = 1.0f;
    bool didMeteorImpactThisFrame_ = false;
    bool didFireProjectile_ = false;

    static constexpr float kModelCollisionRadius = 0.85f;
    static constexpr float kPlayerCollisionRadius = 0.6f;
    static constexpr float kFirstAttackDelay = 5.0f;
    static constexpr float kMoveDuration = 3.0f;
    static constexpr float kMoveSpeed = 3.0f;
    static constexpr float kPreferredDistance = 8.0f;
    static constexpr float kMinimumDistance = 5.0f;
    static constexpr float kDistanceCorrection = 0.8f;

    static constexpr float kChargeWindupDuration = 0.6f;
    static constexpr float kChargeDuration = 2.0f;
    static constexpr float kChargeSpeed = 14.0f;
    static constexpr float kProjectileRecoveryDuration = 0.7f;
    static constexpr float kProjectileSpreadAngle = 0.35f;
    static constexpr float kBulletSpeed = 7.0f;
    static constexpr float kBulletLifeTime = 4.0f;
    static constexpr float kBulletSpawnDistance = 1.2f;
    static constexpr float kBulletScale = 0.3f;
    static constexpr float kBulletHitRadius = 0.65f;

    static constexpr float kSummonRecoveryDuration = 0.7f;
    static constexpr float kMinionSpawnDistance = 2.0f;
    static constexpr float kMinionScale = 1.1f;
    static constexpr float kMinionSpeed = 2.5f;
    static constexpr int kMinionHp = 10;
    static constexpr float kMinionCollisionRadius = 0.8f;
    static constexpr float kMinionHitRadius = 0.85f;
    static constexpr float kOuterMinionSpawnInterval = 10.0f;
    static constexpr int kOuterMinionSpawnCount = 3;
    static constexpr int kMinionMaximumCount = 10;
    static constexpr float kOuterMinionFieldMargin = 0.9f;

    static constexpr int kAttackMinimumCount = 3;
    static constexpr int kAttackMaximumCount = 10;

    static constexpr float kUltimateInterval = 12.0f;
    static constexpr int kMeteorCount = 10;
    static constexpr float kMeteorAttackDuration = 4.0f;
    static constexpr float kMeteorMinimumSpawnHeight = 14.4f;
    static constexpr float kMeteorMaximumSpawnHeight = 20.4f;
    static constexpr float kMeteorFallSpeed = 6.0f;
    static constexpr float kMeteorRotationSpeed = 3.0f;
    static constexpr float kMeteorScale = 2.4f;
    static constexpr float kMeteorGroundHeight = 2.4f;
    static constexpr float kMeteorHitRadius = 4.5f;
    static constexpr float kMeteorFieldMargin = 4.5f;
    static constexpr float kMeteorFallbackFieldHalfSize = 18.0f;
    static constexpr float kMeteorSeparationPadding = 0.25f;
    static constexpr float kMeteorDamageIndicatorGroundHeight = 0.03f;
    static constexpr float kMeteorCountdownRingGroundHeight = 0.04f;
    static constexpr float kMeteorImpactFlashGroundHeight = 0.05f;
    static constexpr float kMeteorIndicatorGroundRotation =
        1.570796327f;
    static constexpr float kMeteorCountdownRingMinimumScale = 0.05f;
    static constexpr float kMeteorImpactHoldDuration = 0.15f;
    static constexpr float kMeteorPoolHiddenHeight = -1000.0f;
    static constexpr int kMeteorLayoutAttempts = 10;
    static constexpr int kMeteorPositionAttempts = 100;
    static constexpr int kMeteorFallbackRows = 4;
    static constexpr int kMeteorFallbackColumns = 3;
};
