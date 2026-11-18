#pragma once

#include <cstdint>

#include "Enemy.h"

namespace MTEngine {
    class Input;
    class Scene;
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
        GameCamera& gameCamera);

    GameSceneResult Update(float deltaTime);

private:
    bool FindField();

    void KeepInsideField(
        MTEngine::SceneObject& object,
        float radius) const;

    MTEngine::Scene* scene_ = nullptr;
    MTEngine::Input* input_ = nullptr;
    Player* player_ = nullptr;
    PlayerBulletManager* playerBulletManager_ = nullptr;
    GameCamera* gameCamera_ = nullptr;
    Enemy enemy_;
    uint64_t fieldObjectId_ = 0;

    static constexpr float kPlayerRadius = 0.5f;
    static constexpr float kEnemyRadius = 0.75f;
};

