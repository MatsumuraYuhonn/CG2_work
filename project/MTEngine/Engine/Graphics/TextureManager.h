#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <string>
#include <unordered_map>
#include <vector>
#include "externals/DirectXTex/DirectXTex.h"
#include "MTEngine/Engine/Math/Vector.h"

namespace MTEngine {

    class DescriptorHeapManager;

}

// テクスチャリソースおよびSRVを管理するクラス
namespace MTEngine {

    class TextureManager {
    public:
        struct TextureData {
            Microsoft::WRL::ComPtr<ID3D12Resource> resource;
            DirectX::TexMetadata metadata;
            D3D12_CPU_DESCRIPTOR_HANDLE srvHandleCPU;
            D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU;
        };

        // 初期化
        void Initialize(Microsoft::WRL::ComPtr<ID3D12Device> device, DescriptorHeapManager* srvHeapManager);

        // ファイルからテクスチャを読み込み、リソースおよびSRVを作成する
        // filePath: 読み込むファイルのパス
        // commandList: コピー転送に使用するコマンドリスト
        bool Load(const std::string& filePath, Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList);

        // 読み込み済みテクスチャのGPUハンドルを取得する。
        // 未読み込みの場合はfalseを返す。
        bool TryGetGPUDescriptorHandle(
            const std::string& filePath,
            D3D12_GPU_DESCRIPTOR_HANDLE& handle) const;

        // 読み込み済みテクスチャのピクセルサイズを取得する。
        // 未読み込みの場合はfalseを返す。
        bool TryGetTextureSize(
            const std::string& filePath,
            Vector2& textureSize) const;

    private:
        // テクスチャファイルをロード
        bool LoadTextureFile(
            const std::string& filePath,
            DirectX::ScratchImage& mipImages);

        // テクスチャ用GPUリソースの生成
        Microsoft::WRL::ComPtr<ID3D12Resource> CreateTextureResource(const DirectX::TexMetadata& metadata);

        // テクスチャデータをCPUからGPUへアップロードする
        // 戻り値: 転送完了まで生存させる中間リソース
        [[nodiscard]]
        Microsoft::WRL::ComPtr<ID3D12Resource> UploadTextureData(
            Microsoft::WRL::ComPtr<ID3D12Resource> texture,
            const DirectX::ScratchImage& mipImages,
            Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList);

    private:
        Microsoft::WRL::ComPtr<ID3D12Device> device_ = nullptr;
        DescriptorHeapManager* srvHeapManager_ = nullptr;

        // ファイルパスをキーにしたテクスチャ管理マップ
        std::unordered_map<std::string, TextureData> textures_;

        // アップロード用中間リソースの保持（生存期間管理）
        std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> intermediateResources_;
    };

}
