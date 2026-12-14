#pragma once

#include <chrono>
#include <string>

#include "MTEngine/Engine/Debug/DebugCamera.h"
#include "MTEngine/Engine/Editor/BaseEditor.h"
#include "MTEngine/Engine/Graphics/DescriptorHeapManager.h"
#include "MTEngine/Engine/Graphics/Renderer.h"
#include "MTEngine/Engine/Particle/ParticleEditor.h"
#include "MTEngine/Engine/Particle/ParticleEffectSerializer.h"
#include "MTEngine/Engine/Particle/ParticleSystem.h"

namespace Game {

    class ParticleEffectController {
    public:
        void Initialize(
            ID3D12Device* device,
            MTEngine::DescriptorHeapManager* srvHeapManager,
            ID3D12GraphicsCommandList* commandList,
            MTEngine::BaseEditor* editor,
            const std::string& filePath) {

            MTEngine::ParticleEffectData particleData;
            if (!MTEngine::ParticleEffectSerializer::Load(
                filePath,
                particleData)) {
                MTEngine::ParticleEffectSerializer::Save(
                    filePath,
                    particleData);
            }

            particleSystem_.Initialize(
                device,
                srvHeapManager,
                commandList,
                particleData);

            particleEditor_.Initialize(
                &particleSystem_,
                filePath,
                particleData);

            editor->RegisterGameObject(
                "Particle Emitter",
                [this]() {
                    particleEditor_.Draw();
                });

            previousFrameTime_ = Clock::now();
        }

        void Update() {
            const Clock::time_point currentTime = Clock::now();
            const std::chrono::duration<float> elapsed =
                currentTime - previousFrameTime_;
            previousFrameTime_ = currentTime;

            particleSystem_.Update(elapsed.count());
        }

        void Draw(
            MTEngine::Renderer* renderer,
            MTEngine::DebugCamera& debugCamera) {
            particleSystem_.Draw(renderer, debugCamera);
        }

        void Finalize() {
            particleEditor_.SaveCurrentData();
        }

    private:
        using Clock = std::chrono::steady_clock;

        MTEngine::ParticleSystem particleSystem_;
        MTEngine::ParticleEditor particleEditor_;
        Clock::time_point previousFrameTime_{};
    };

}
