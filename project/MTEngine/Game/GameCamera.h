#pragma once

#include "MTEngine/Engine/Debug/DebugCamera.h"

namespace MTEngine {
    class Input;
}

class GameCamera : public MTEngine::DebugCamera {
public:
    void Initialize(const MTEngine::Input& input);

    void Update(
        const MTEngine::Input& input,
        const MTEngine::Vector3& target,
        float deltaTime);

    void StartShake();

    void DrawInspector();

private:
    float shakeTimer_ = 0.0f;
    float shakeElapsedTime_ = 0.0f;

    static constexpr float kDistance = 50.0f;
    static constexpr float kPitch = 1.0f;
    static constexpr float kShakeDuration = 0.35f;
    static constexpr float kShakeIntensity = 0.45f;
    static constexpr float kShakeFrequencyX = 73.0f;
    static constexpr float kShakeFrequencyY = 91.0f;
    static constexpr float kShakeFrequencyZ = 61.0f;
};
