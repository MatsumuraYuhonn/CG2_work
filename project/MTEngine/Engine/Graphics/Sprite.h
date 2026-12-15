#pragma once
#include <Windows.h>
#include <d3d12.h>
#include <wrl.h>
#include <cstdint>
#include <string>
#include "MTEngine/Engine/Math/Vector.h"
#include "MTEngine/Engine/Math/Transform.h"
#include "MTEngine/Engine/Math/Matrix.h"

// スプライトの描画に必要なマテリアル定数バッファ用構造体
namespace MTEngine {

    class TextureManager;
    enum class LightingMode : int32_t {
        None = 0,
        Lambert = 1,
        HalfLambert = 2,
        Phong = 3,
        BlinnPhong = 4,
    };

    struct Material {
        Vector4 color;              // スプライトの色情報
        int32_t enabledLighting;    // ライティングの有効/無効フラグ
        float padding[3];           // アライメント用パディング
        Matrix4x4 uvTransform;      // UV変換行列
        int32_t lightingMode;
        int32_t useTexture;
        int32_t isSelected;
        float shininess;
        float padding3[2];
    };

}


// 2Dスプライト描画クラス
namespace MTEngine {

    class Sprite {
    public:
        // 初期化：リソース作成やバッファビューの構築を行う
        void Initialize(Microsoft::WRL::ComPtr<ID3D12Device> device, uint32_t width, uint32_t height, D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU);

        // 読み込み済みテクスチャの情報から初期サイズとSRVを設定する。
        bool Initialize(
            Microsoft::WRL::ComPtr<ID3D12Device> device,
            const TextureManager& textureManager,
            const std::string& textureFilePath);

        // 更新処理：座標変換行列の転送など
        void Update(const Matrix4x4& projectionMatrix);

        // 描画処理：コマンドリストへのバインドとドローコール
        // commandList: 使用するグラフィックスコマンドリスト
        // directionalLightResource: ライティング用定数バッファリソース
        void Draw(Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList, ID3D12Resource* directionalLightResource);

        void SetTextureSrvHandle(D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU) {
            textureSrvHandleGPU_ = textureSrvHandleGPU;
        }

        // 座標
        void SetPosition(const Vector2& position);
        Vector2 GetPosition() const;

        // 回転角度（ラジアン）
        void SetRotation(float rotation);
        float GetRotation() const;

        // 色
        void SetColor(const Vector4& color);
        const Vector4& GetColor() const;

        // 表示サイズ
        void SetSize(const Vector2& size);
        Vector2 GetSize() const;

        // アンカーポイント
        void SetAnchorPoint(const Vector2& anchorPoint);
        Vector2 GetAnchorPoint() const;

        // 左右フリップ
        void SetFlipX(bool isFlipX);
        bool GetFlipX() const;

        // 上下フリップ
        void SetFlipY(bool isFlipY);
        bool GetFlipY() const;

        // テクスチャの切り取り範囲をピクセル単位で指定する。
        bool SetTextureRect(
            const Vector2& leftTop,
            const Vector2& size);
        Vector2 GetTextureLeftTop() const;
        Vector2 GetTextureRectSize() const;
        Vector2 GetTextureFullSize() const;

    public:
        Transform transform{};      // ワールド変換
        Transform uvTransform{};    // UV変換
        Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f }; // 頂点カラー

        void UpdateVertexData();

        Vector2 anchorPoint_ = { 0.0f, 0.0f };

        bool isFlipX_ = false;
        bool isFlipY_ = false;

        Vector2 textureFullSize_ = { 0.0f, 0.0f };
        Vector2 textureLeftTop_ = { 0.0f, 0.0f };
        Vector2 textureRectSize_ = { 0.0f, 0.0f };

    private:
        Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
        D3D12_VERTEX_BUFFER_VIEW vertexBufferView_{};
        Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
        D3D12_INDEX_BUFFER_VIEW indexBufferView_{};
        Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
        Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;

        D3D12_GPU_DESCRIPTOR_HANDLE textureSrvHandleGPU_{};
        uint32_t width_ = 0;
        uint32_t height_ = 0;
    };

}

