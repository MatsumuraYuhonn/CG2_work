#include <memory>

#include "MTEngine/Engine/Base/Engine.h"
#include "MTEngine/Engine/Scene/SceneManager.h"
#include "MTEngine/Game/Scene/GameSceneFactory.h"
#include "MTEngine/Game/Scene/SceneNames.h"

namespace {

    class GameApplication final : public MTEngine::Engine {
    protected:
        void OnInitialize() override {
            Game::GameSceneContext context;
            context.device = GetDevice();
            context.srvHeapManager =
                GetRenderer()->GetSrvHeapManager();
            context.commandList = GetCommandList();
            context.editor = GetEditor();
            context.renderer = GetRenderer();
            context.debugCamera = &GetDebugCamera();
            context.sceneData = &GetScene();

            sceneFactory_.Initialize(
                GetInput(),
                &sceneManager_,
                context,
                kSceneFilePath,
                kParticleFilePath);

            sceneManager_.Initialize(&sceneFactory_);
            sceneManager_.ChangeScene(Game::SceneNames::kTitle);
        }

        void OnUpdate() override {
            sceneManager_.Update();
        }

        void OnDraw() override {
            sceneManager_.Draw();
        }

        void OnFinalize() override {
            sceneManager_.Finalize();
        }

    private:
        static constexpr const char* kSceneFilePath =
            "MTEngine/Assets/Scenes/main.scene.json";

        static constexpr const char* kParticleFilePath =
            "MTEngine/Assets/Particles/fire.json";

        Game::GameSceneFactory sceneFactory_;
        MTEngine::SceneManager sceneManager_;
    };
}

int WINAPI WinMain(
    _In_ HINSTANCE,
    _In_opt_ HINSTANCE,
    _In_ LPSTR,
    _In_ int) {

    auto game = std::make_unique<GameApplication>();

    game->Initialize();
    game->Run();
    game->Finalize();

    return 0;
}
