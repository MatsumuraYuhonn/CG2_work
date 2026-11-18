#include "ClearScene.h"

#include "MTEngine/Engine/Input/Input.h"

#ifdef USE_IMGUI
#include "externals/imgui/imgui.h"
#endif

void ClearScene::Initialize(MTEngine::Input& input) {
    input_ = &input;
}

bool ClearScene::Update() const {
    if (!input_) {
        return false;
    }

    return input_->TriggerKey(DIK_SPACE);
}

void ClearScene::Draw() const {
#ifdef USE_IMGUI
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const ImVec2 center = viewport->GetCenter();

    ImGui::SetNextWindowPos(
        center,
        ImGuiCond_Always,
        ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowBgAlpha(0.85f);

    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoDecoration |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings;

    ImGui::Begin("ClearScene", nullptr, flags);
    ImGui::Text("GAME CLEAR!");
    ImGui::Separator();
    ImGui::Text("Press SPACE to return to Title");
    ImGui::End();
#endif
}
