#pragma once

#include <cstdint>

namespace MTEngine {
    class Input;
    class Scene;
    struct SceneObject;
    struct Vector3;
}

class Player {
public:
    bool Initialize(
        MTEngine::Scene& scene,
        MTEngine::Input& input);

    void Update(float deltaTime);

    void FaceTarget(const MTEngine::Vector3& targetPosition);

    void TakeDamage(int damage);

    bool IsDead() const;

    bool IsDodging() const;

    bool ConsumeDodgeStarted();

    bool ConsumeDamageTaken();

    MTEngine::SceneObject* GetSceneObject();
    const MTEngine::SceneObject* GetSceneObject() const;

private:
    MTEngine::Scene* scene_ = nullptr;
    MTEngine::Input* input_ = nullptr;
    uint64_t objectId_ = 0;
    float dodgeDirectionX_ = 0.0f;
    float dodgeDirectionZ_ = 0.0f;
    float dodgeTimer_ = 0.0f;
    float dodgeCooldownTimer_ = 0.0f;
    float damageInvincibilityTimer_ = 0.0f;
    bool isDodging_ = false;
    bool didStartDodge_ = false;
    bool didTakeDamage_ = false;

    static constexpr float kMoveSpeed = 5.0f;
    static constexpr float kDodgeSpeed = 15.0f;
    static constexpr float kDodgeDuration = 0.15f;
    static constexpr float kDodgeCooldown = 0.75f;
    static constexpr float kDamageInvincibilityDuration = 1.0f;
    static constexpr float kDamageFlashInterval = 0.1f;
};

