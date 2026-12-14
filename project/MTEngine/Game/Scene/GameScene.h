#pragma once

#include <string>
#include <utility>

#include "MTEngine/Engine/Debug/DebugCamera.h"
#include "MTEngine/Engine/Editor/BaseEditor.h"
#include "MTEngine/Engine/Graphics/DescriptorHeapManager.h"
#include "MTEngine/Engine/Graphics/Renderer.h"
#include "MTEngine/Engine/Scene/BaseScene.h"
#include "MTEngine/Engine/Scene/Scene.h"
#include "MTEngine/Engine/Scene/SceneSerializer.h"
#include "MTEngine/Game/ParticleEffectController.h"

namespace Game {

    // Engineが所有する機能をGameSceneから参照するための非所有コンテキスト。
    struct GameSceneContext {
        ID3D12Device* device = nullptr;
        MTEngine::DescriptorHeapManager* srvHeapManager = nullptr;
        ID3D12GraphicsCommandList* commandList = nullptr;
        MTEngine::BaseEditor* editor = nullptr;
        MTEngine::Renderer* renderer = nullptr;
        MTEngine::DebugCamera* debugCamera = nullptr;
        MTEngine::Scene* sceneData = nullptr;
    };

    class GameScene final : public MTEngine::BaseScene {
    public:
        GameScene(
            GameSceneContext context,
            std::string sceneFilePath,
            std::string particleFilePath)
            : context_(context),
              sceneFilePath_(std::move(sceneFilePath)),
              particleFilePath_(std::move(particleFilePath)) {
        }

        void Initialize() override {
            MTEngine::SceneSerializer::Load(
                sceneFilePath_,
                *context_.sceneData);

            particleEffectController_.Initialize(
                context_.device,
                context_.srvHeapManager,
                context_.commandList,
                context_.editor,
                particleFilePath_);
        }

        void Update() override {
            particleEffectController_.Update();
        }

        void Draw() override {
            particleEffectController_.Draw(
                context_.renderer,
                *context_.debugCamera);
        }

        void Finalize() override {
            particleEffectController_.Finalize();
            MTEngine::SceneSerializer::Save(
                sceneFilePath_,
                *context_.sceneData);
        }

    private:
        GameSceneContext context_;
        std::string sceneFilePath_;
        std::string particleFilePath_;
        ParticleEffectController particleEffectController_;
    };

}
