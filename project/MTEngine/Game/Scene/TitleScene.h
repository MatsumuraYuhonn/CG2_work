#pragma once

#include "MTEngine/Engine/Input/Input.h"
#include "MTEngine/Engine/Scene/BaseScene.h"
#include "MTEngine/Engine/Scene/SceneManager.h"
#include "MTEngine/Game/Scene/SceneNames.h"

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#endif

namespace Game {

    class TitleScene final : public MTEngine::BaseScene {
    public:
        TitleScene(
            MTEngine::Input* input,
            MTEngine::SceneManager* sceneManager)
            : input_(input),
              sceneManager_(sceneManager) {
        }

        void Initialize() override {
        }

        void Update() override {
#ifdef USE_IMGUI
            ImGui::Begin("Title");
            ImGui::Text("MTEngine");
            ImGui::Separator();
            ImGui::Text("Press Enter to start");
            ImGui::End();
#endif

            if (!input_ || !input_->TriggerKey(DIK_RETURN)) {
                return;
            }

            if (sceneManager_) {
                sceneManager_->ChangeScene(SceneNames::kGame);
            }
        }

        void Draw() override {
        }

        void Finalize() override {
        }

    private:
        MTEngine::Input* input_ = nullptr;
        MTEngine::SceneManager* sceneManager_ = nullptr;
    };

}
