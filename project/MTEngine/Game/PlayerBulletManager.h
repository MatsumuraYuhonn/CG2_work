#pragma once

#include <cstdint>
#include <vector>

#include "MTEngine/Engine/Math/Vector.h"

namespace MTEngine {
    class Scene;
}

struct PlayerAttackTarget {
    uint64_t objectId = 0;
    MTEngine::Vector3 position{};
    float radius = 0.0f;
};

struct PlayerAttackHit {
    uint64_t targetObjectId = 0;
    int damage = 0;
};

class PlayerBulletManager {
public:
    bool Initialize(MTEngine::Scene& scene);

    std::vector<PlayerAttackHit> Update(
        float deltaTime,
        const MTEngine::Vector3& playerPosition,
        const MTEngine::Vector3& targetPosition,
        const std::vector<PlayerAttackTarget>& targets);

    bool TryActivateUltimate();

    int GetHitCountTowardUltimate() const {
        return hitCountTowardUltimate_;
    }

    int GetUltimateChargeCount() const {
        return ultimateChargeCount_;
    }

    void Clear();

private:
    struct Bullet {
        uint64_t objectId = 0;
        MTEngine::Vector3 direction{};
        float remainingLife = 0.0f;
        int damage = 1;
    };

    void Fire(
        const MTEngine::Vector3& playerPosition,
        const MTEngine::Vector3& targetPosition);

    void FireInDirection(
        const MTEngine::Vector3& playerPosition,
        const MTEngine::Vector3& direction);

    void CreateBullet(
        const MTEngine::Vector3& spawnPosition,
        const MTEngine::Vector3& direction,
        int damage);

    void FireUltimateBurst(
        const MTEngine::Vector3& playerPosition);

    std::vector<PlayerAttackHit> UpdateBullets(
        float deltaTime,
        const std::vector<PlayerAttackTarget>& targets);

    void RegisterHit();

    MTEngine::Scene* scene_ = nullptr;
    std::vector<Bullet> bullets_;

    float fireTimer_ = 0.0f;
    float ultimateWaveTimer_ = 0.0f;
    int hitCountTowardUltimate_ = 0;
    int ultimateChargeCount_ = 0;
    int ultimateWavesRemaining_ = 0;
    static constexpr float kFireInterval = 0.2f;
    static constexpr float kBulletSpeed = 15.0f;
    static constexpr float kBulletLifeTime = 3.0f;
    static constexpr float kSpawnDistance = 0.8f;
    static constexpr float kBulletCollisionRadius = 0.2f;
    static constexpr int kHitsPerUltimateCharge = 50;
    static constexpr int kUltimateDirectionCount = 16;
    static constexpr int kUltimateWaveCount = 3;
    static constexpr int kUltimateBulletDamage = 3;
    static constexpr float kUltimateWaveInterval = 0.18f;
};
