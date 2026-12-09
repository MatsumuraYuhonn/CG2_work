#include "Player.h"

#include <cmath>

#include "MTEngine/Engine/Input/Input.h"
#include "MTEngine/Engine/Scene/Scene.h"
#include "MTEngine/Engine/Scene/SceneObject.h"

bool Player::Initialize(
    MTEngine::Scene& scene,
    MTEngine::Input& input) {

    scene_ = &scene;
    input_ = &input;
    dodgeDirectionX_ = 0.0f;
    dodgeDirectionZ_ = 0.0f;
    dodgeTimer_ = 0.0f;
    dodgeCooldownTimer_ = 0.0f;
    damageInvincibilityTimer_ = 0.0f;
    isDodging_ = false;
    didStartDodge_ = false;
    didTakeDamage_ = false;

    for (const MTEngine::SceneObject& object : scene.GetObjects()) {
        if (object.name == "Player") {
            objectId_ = object.id;
            return true;
        }
    }

    return false;
}

void Player::Update(float deltaTime) {
    if (!scene_ || !input_) {
        return;
    }

    MTEngine::SceneObject* object =
        scene_->FindObject(objectId_);

    if (!object) {
        return;
    }

    float moveX = 0.0f;
    float moveZ = 0.0f;
    float moveSpeed = kMoveSpeed;
    isDodging_ = false;

    if (damageInvincibilityTimer_ > 0.0f) {
        damageInvincibilityTimer_ -= deltaTime;

        if (damageInvincibilityTimer_ < 0.0f) {
            damageInvincibilityTimer_ = 0.0f;
        }

        const int flashCount = static_cast<int>(
            damageInvincibilityTimer_ / kDamageFlashInterval);
        object->isVisible = flashCount % 2 == 0;
    } else {
        object->isVisible = true;
    }

    if (dodgeCooldownTimer_ > 0.0f) {
        dodgeCooldownTimer_ -= deltaTime;

        if (dodgeCooldownTimer_ < 0.0f) {
            dodgeCooldownTimer_ = 0.0f;
        }
    }

    if (dodgeTimer_ > 0.0f) {
        isDodging_ = true;
        dodgeTimer_ -= deltaTime;
        moveX = dodgeDirectionX_;
        moveZ = dodgeDirectionZ_;
        moveSpeed = kDodgeSpeed;
    } else {
        dodgeTimer_ = 0.0f;

        // キーボード
        if (input_->PushKey(DIK_W)) {
            moveZ += 1.0f;
        }
        if (input_->PushKey(DIK_S)) {
            moveZ -= 1.0f;
        }
        if (input_->PushKey(DIK_D)) {
            moveX += 1.0f;
        }
        if (input_->PushKey(DIK_A)) {
            moveX -= 1.0f;
        }

        // コントローラー
        const MTEngine::GamePad* gamePad =
            input_->GetGamePad();

        if (gamePad && gamePad->IsConnected()) {
            const MTEngine::StickState& stick =
                gamePad->GetLeftStick();

            moveX += stick.x;
            moveZ += stick.y;
        }
    }

    // 斜め移動が速くならないよう正規化
    float length =
        std::sqrt(moveX * moveX + moveZ * moveZ);

    if (length > 1.0f) {
        moveX /= length;
        moveZ /= length;
        length = 1.0f;
    }

    const bool isDodgeKeyTriggered =
        input_->TriggerKey(DIK_LSHIFT) ||
        input_->TriggerKey(DIK_RSHIFT);

    if (dodgeTimer_ <= 0.0f &&
        dodgeCooldownTimer_ <= 0.0f &&
        isDodgeKeyTriggered &&
        length > 0.001f) {

        dodgeDirectionX_ = moveX / length;
        dodgeDirectionZ_ = moveZ / length;
        dodgeTimer_ = kDodgeDuration;
        dodgeCooldownTimer_ = kDodgeCooldown;
        isDodging_ = true;
        didStartDodge_ = true;
        moveX = dodgeDirectionX_;
        moveZ = dodgeDirectionZ_;
        moveSpeed = kDodgeSpeed;
        length = 1.0f;
    }

    object->transform.translate.x +=
        moveX * moveSpeed * deltaTime;

    object->transform.translate.z +=
        moveZ * moveSpeed * deltaTime;

}

void Player::FaceTarget(
    const MTEngine::Vector3& targetPosition) {

    MTEngine::SceneObject* object = GetSceneObject();

    if (!object) {
        return;
    }

    const float directionX =
        targetPosition.x - object->transform.translate.x;
    const float directionZ =
        targetPosition.z - object->transform.translate.z;
    const float directionLength = std::sqrt(
        directionX * directionX +
        directionZ * directionZ);

    if (directionLength <= 0.001f) {
        return;
    }

    object->transform.rotate.y =
        std::atan2(-directionX, directionZ);
}

void Player::TakeDamage(int damage) {
    if (damage <= 0 || damageInvincibilityTimer_ > 0.0f) {
        return;
    }

    MTEngine::SceneObject* object = GetSceneObject();

    if (!object || object->hp <= 0) {
        return;
    }

    object->hp -= damage;

    if (object->hp < 0) {
        object->hp = 0;
    }

    damageInvincibilityTimer_ = kDamageInvincibilityDuration;
    object->isVisible = false;
    didTakeDamage_ = true;
}

bool Player::IsDead() const {
    const MTEngine::SceneObject* object = GetSceneObject();
    return !object || object->hp <= 0;
}

bool Player::IsDodging() const {
    return isDodging_;
}

bool Player::ConsumeDodgeStarted() {
    const bool didStartDodge = didStartDodge_;
    didStartDodge_ = false;
    return didStartDodge;
}

bool Player::ConsumeDamageTaken() {
    const bool didTakeDamage = didTakeDamage_;
    didTakeDamage_ = false;
    return didTakeDamage;
}

const MTEngine::SceneObject*
Player::GetSceneObject() const {
    if (!scene_) {
        return nullptr;
    }

    return scene_->FindObject(objectId_);
}

MTEngine::SceneObject* Player::GetSceneObject() {
    if (!scene_) {
        return nullptr;
    }

    return scene_->FindObject(objectId_);
}
