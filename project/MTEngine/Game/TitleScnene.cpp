#include "TitleScnene.h"

#include "MTEngine/Engine/Base/Window.h"
#include "MTEngine/Engine/Graphics/PipelineManager.h"
#include "MTEngine/Engine/Graphics/Renderer.h"
#include "MTEngine/Engine/Graphics/Sprite.h"
#include "MTEngine/Engine/Graphics/TextureManager.h"
#include "MTEngine/Engine/Input/Input.h"
#include "MTEngine/Engine/Math/Matrix.h"

namespace {
    MTEngine::Matrix4x4 MakeScreenProjectionMatrix() {
        MTEngine::Matrix4x4 result{};
        result.m[0][0] =
            2.0f / static_cast<float>(MTEngine::Window::kClientWidth);
        result.m[1][1] =
            -2.0f / static_cast<float>(MTEngine::Window::kClientHeight);
        result.m[2][2] = 1.0f;
        result.m[3][0] = -1.0f;
        result.m[3][1] = 1.0f;
        result.m[3][3] = 1.0f;
        return result;
    }
}

void TitleScnene::Initialize(
    MTEngine::Input& input,
    MTEngine::Renderer& renderer) {

    input_ = &input;
    renderer_ = &renderer;

    Microsoft::WRL::ComPtr<ID3D12Device> device =
        renderer.GetDevice();
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList =
        renderer.GetCommandList();
    textureManager_ = std::make_unique<MTEngine::TextureManager>();
    textureManager_->Initialize(
        device,
        renderer.GetSrvHeapManager());

    constexpr const char* kTexturePath =
        "MTEngine/Assets/Resources/Scene/TitleScreen.png";

    if (!textureManager_->Load(kTexturePath, commandList)) {
        return;
    }

    D3D12_GPU_DESCRIPTOR_HANDLE textureHandle{};
    if (!textureManager_->TryGetGPUDescriptorHandle(
        kTexturePath,
        textureHandle)) {
        return;
    }

    backgroundSprite_ = std::make_unique<MTEngine::Sprite>();
    backgroundSprite_->Initialize(
        device,
        MTEngine::Window::kClientWidth,
        MTEngine::Window::kClientHeight,
        textureHandle);
    backgroundSprite_->Update(MakeScreenProjectionMatrix());
}

bool TitleScnene::Update() const {
    if (!input_) {
        return false;
    }

    return input_->TriggerKey(DIK_SPACE);
}

void TitleScnene::Draw() {
    if (!renderer_ || !backgroundSprite_) {
        return;
    }

    renderer_->SetPipelineState(
        MTEngine::BlendMode::kBlendModeNormal,
        MTEngine::DepthWriteMode::kDisable);
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList =
        renderer_->GetCommandList();
    backgroundSprite_->Draw(commandList, nullptr);
    renderer_->SetPipelineState(
        MTEngine::BlendMode::kBlendModeNormal,
        MTEngine::DepthWriteMode::kEnable);
}

