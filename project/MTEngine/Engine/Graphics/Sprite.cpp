#include "Sprite.h"
#include <cassert>
#include "Model.h"
#include "MTEngine/Engine/Math/Matrix.h"
#include "MTEngine/Engine/Graphics/TextureManager.h"
#include <utility>

namespace MTEngine {

    extern Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(Microsoft::WRL::ComPtr<ID3D12Device> device, size_t sizeInBytes);

    extern Matrix4x4 MakeIdentityMatrix();

    extern Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate);


    void Sprite::Initialize(
        Microsoft::WRL::ComPtr<ID3D12Device> device,
        uint32_t width,
        uint32_t height,
        D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU) {

        width_ = width;
        height_ = height;
        textureSrvHandleGPU_ = textureSrvHandleGPU;
        textureFullSize_ = {
            static_cast<float>(width),
            static_cast<float>(height)
        };
        textureLeftTop_ = { 0.0f, 0.0f };
        textureRectSize_ = textureFullSize_;

        // 初期トランスフォーム
        transform = {
            {1.0f, 1.0f, 1.0f},
            {0.0f, 0.0f, 0.0f},
            {0.0f, 0.0f, 0.0f}
        };

        // 初期UVトランスフォーム
        uvTransform = {
            {1.0f, 1.0f, 1.0f},
            {0.0f, 0.0f, 0.0f},
            {0.0f, 0.0f, 0.0f}
        };

        // 頂点リソースの作成
        vertexResource_ = CreateBufferResource(
            device,
            sizeof(VertexData) * 4);

        vertexBufferView_.BufferLocation =
            vertexResource_->GetGPUVirtualAddress();

        vertexBufferView_.SizeInBytes =
            sizeof(VertexData) * 4;

        vertexBufferView_.StrideInBytes =
            sizeof(VertexData);

        // アンカーポイントとフリップ状態を反映して頂点を作成
        UpdateVertexData();

        // インデックスリソースの作成
        indexResource_ = CreateBufferResource(
            device,
            sizeof(uint32_t) * 6);

        indexBufferView_.BufferLocation =
            indexResource_->GetGPUVirtualAddress();

        indexBufferView_.SizeInBytes =
            sizeof(uint32_t) * 6;

        indexBufferView_.Format =
            DXGI_FORMAT_R32_UINT;

        // インデックスデータの書き込み
        uint32_t* indexData = nullptr;

        indexResource_->Map(
            0,
            nullptr,
            reinterpret_cast<void**>(&indexData));

        indexData[0] = 0;
        indexData[1] = 1;
        indexData[2] = 2;

        indexData[3] = 1;
        indexData[4] = 3;
        indexData[5] = 2;

        indexResource_->Unmap(0, nullptr);

        // マテリアル用定数バッファ
        materialResource_ = CreateBufferResource(
            device,
            (sizeof(Material) + 255) & ~255);

        // 座標変換行列用定数バッファ
        transformationMatrixResource_ =
            CreateBufferResource(
                device,
                (sizeof(TransformationMatrix) + 255) & ~255);
    }

    bool Sprite::Initialize(
        Microsoft::WRL::ComPtr<ID3D12Device> device,
        const TextureManager& textureManager,
        const std::string& textureFilePath) {

        D3D12_GPU_DESCRIPTOR_HANDLE textureHandle{};
        if (!textureManager.TryGetGPUDescriptorHandle(
                textureFilePath,
                textureHandle)) {
            return false;
        }

        Vector2 textureSize{};
        if (!textureManager.TryGetTextureSize(
                textureFilePath,
                textureSize)) {
            return false;
        }

        Initialize(
            device,
            static_cast<uint32_t>(textureSize.x),
            static_cast<uint32_t>(textureSize.y),
            textureHandle);
        return true;
    }

    void Sprite::Update(const Matrix4x4& projectionMatrix) {

        Material* materialData = nullptr;
        materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData));
        materialData->color = color;
        materialData->enabledLighting = false;
        materialData->uvTransform = MakeAffineMatrix(uvTransform.scale, uvTransform.rotate, uvTransform.translate);
        materialData->lightingMode = 0;
        materialData->useTexture = true;
        materialData->isSelected = false;
        materialResource_->Unmap(0, nullptr);

        Matrix4x4 worldMatrix = MakeAffineMatrix(transform.scale, transform.rotate, transform.translate);
        Matrix4x4 wvpMatrix = Multiply(worldMatrix, projectionMatrix);

        TransformationMatrix* wvpData = nullptr;
        transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&wvpData));
        wvpData->WVP = wvpMatrix;
        wvpData->World = worldMatrix;
        wvpData->WorldInverseTranspose =
            Transpose(Inverse(worldMatrix));
        transformationMatrixResource_->Unmap(0, nullptr);
    }

    void Sprite::Draw(Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList, ID3D12Resource* directionalLightResource) {
        commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
        commandList->IASetIndexBuffer(&indexBufferView_);

        commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
        commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());

        if (directionalLightResource) {
            commandList->SetGraphicsRootConstantBufferView(2, directionalLightResource->GetGPUVirtualAddress());
        }
        else {

        }

        commandList->SetGraphicsRootDescriptorTable(3, textureSrvHandleGPU_);

        commandList->DrawIndexedInstanced(6, 1, 0, 0, 0);
    }


    void Sprite::SetPosition(const Vector2& position) {
        transform.translate.x = position.x;
        transform.translate.y = position.y;
    }

    Vector2 Sprite::GetPosition() const {
        return {
            transform.translate.x,
            transform.translate.y
        };
    }

    void Sprite::SetRotation(float rotation) {
        transform.rotate.z = rotation;
    }

    float Sprite::GetRotation() const {
        return transform.rotate.z;
    }

    void Sprite::SetColor(const Vector4& colorValue) {
        color = colorValue;
    }

    const Vector4& Sprite::GetColor() const {
        return color;
    }

    void Sprite::SetSize(const Vector2& size) {
        if (width_ == 0 || height_ == 0) {
            return;
        }

        transform.scale.x =
            size.x / static_cast<float>(width_);

        transform.scale.y =
            size.y / static_cast<float>(height_);
    }

    Vector2 Sprite::GetSize() const {
        return {
            static_cast<float>(width_) * transform.scale.x,
            static_cast<float>(height_) * transform.scale.y
        };
    }

    void Sprite::UpdateVertexData() {
        if (!vertexResource_) {
            return;
        }

        const float left =
            -anchorPoint_.x * static_cast<float>(width_);

        const float right =
            (1.0f - anchorPoint_.x) *
            static_cast<float>(width_);

        const float top =
            -anchorPoint_.y * static_cast<float>(height_);

        const float bottom =
            (1.0f - anchorPoint_.y) *
            static_cast<float>(height_);

        if (textureFullSize_.x <= 0.0f ||
            textureFullSize_.y <= 0.0f) {
            return;
        }

        float uvLeft =
            textureLeftTop_.x / textureFullSize_.x;
        float uvRight =
            (textureLeftTop_.x + textureRectSize_.x) /
            textureFullSize_.x;
        float uvTop =
            textureLeftTop_.y / textureFullSize_.y;
        float uvBottom =
            (textureLeftTop_.y + textureRectSize_.y) /
            textureFullSize_.y;

        if (isFlipX_) {
            std::swap(uvLeft, uvRight);
        }

        if (isFlipY_) {
            std::swap(uvTop, uvBottom);
        }

        VertexData* vertexData = nullptr;
        vertexResource_->Map(
            0,
            nullptr,
            reinterpret_cast<void**>(&vertexData));

        // 左上
        vertexData[0].position = {
            left,
            top,
            0.0f,
            1.0f
        };
        vertexData[0].texcoord = {
            uvLeft,
            uvTop
        };
        vertexData[0].normal = {
            0.0f,
            0.0f,
            -1.0f
        };

        // 右上
        vertexData[1].position = {
            right,
            top,
            0.0f,
            1.0f
        };
        vertexData[1].texcoord = {
            uvRight,
            uvTop
        };
        vertexData[1].normal = {
            0.0f,
            0.0f,
            -1.0f
        };

        // 左下
        vertexData[2].position = {
            left,
            bottom,
            0.0f,
            1.0f
        };
        vertexData[2].texcoord = {
            uvLeft,
            uvBottom
        };
        vertexData[2].normal = {
            0.0f,
            0.0f,
            -1.0f
        };

        // 右下
        vertexData[3].position = {
            right,
            bottom,
            0.0f,
            1.0f
        };
        vertexData[3].texcoord = {
            uvRight,
            uvBottom
        };
        vertexData[3].normal = {
            0.0f,
            0.0f,
            -1.0f
        };

        vertexResource_->Unmap(0, nullptr);
    }

    void Sprite::SetAnchorPoint(
        const Vector2& anchorPoint) {

        anchorPoint_ = anchorPoint;
        UpdateVertexData();
    }

    Vector2 Sprite::GetAnchorPoint() const {
        return anchorPoint_;
    }

    void Sprite::SetFlipX(bool isFlipX) {
        isFlipX_ = isFlipX;
        UpdateVertexData();
    }

    bool Sprite::GetFlipX() const {
        return isFlipX_;
    }

    void Sprite::SetFlipY(bool isFlipY) {
        isFlipY_ = isFlipY;
        UpdateVertexData();
    }

    bool Sprite::GetFlipY() const {
        return isFlipY_;
    }

    bool Sprite::SetTextureRect(
        const Vector2& leftTop,
        const Vector2& size) {

        if (textureFullSize_.x <= 0.0f ||
            textureFullSize_.y <= 0.0f) {
            return false;
        }

        if (leftTop.x < 0.0f || leftTop.y < 0.0f) {
            return false;
        }

        if (size.x <= 0.0f || size.y <= 0.0f) {
            return false;
        }

        if (leftTop.x + size.x > textureFullSize_.x) {
            return false;
        }

        if (leftTop.y + size.y > textureFullSize_.y) {
            return false;
        }

        textureLeftTop_ = leftTop;
        textureRectSize_ = size;
        UpdateVertexData();
        return true;
    }

    Vector2 Sprite::GetTextureLeftTop() const {
        return textureLeftTop_;
    }

    Vector2 Sprite::GetTextureRectSize() const {
        return textureRectSize_;
    }

    Vector2 Sprite::GetTextureFullSize() const {
        return textureFullSize_;
    }

}
