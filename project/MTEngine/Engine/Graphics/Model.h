#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <optional>
#include <memory>
#include <vector>
#include <string>
#include <unordered_map>
#include "MTEngine/Engine/Math/Vector.h" 
#include "MTEngine/Engine/Graphics/ConstantBuffer.h"
#include "MTEngine/Engine/Graphics/TextureManager.h"

namespace MTEngine {

    struct VertexData {
        Vector4 position;
        Vector2 texcoord;
        Vector3 normal;
    };

    struct MaterialData {
        std::string textureFilePath;
    };

    struct MeshData {
        std::vector<VertexData> vertices;
        MaterialData material;
    };

    struct ModelData {
        std::vector<MeshData> meshes;
    };

    // 前方宣言 (TextureManagerの実装に合わせて適宜調整してください)
    class TextureManager;

    class Model {
    public:
        // OBJの読み込みに成功した場合はModelData、失敗した場合はstd::nulloptを返す。
        static std::optional<ModelData> LoadObjFile(
            const std::string& directoryPath,
            const std::string& filename);

        Model();
        ~Model();

        bool Initialize(Microsoft::WRL::ComPtr<ID3D12Device> device, const ModelData& modelData);
        void Draw(Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList, TextureManager* textureManager);
        void DrawTextured(
            Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList,
            TextureManager* textureManager);
        void DrawTexturedInstanced(
            Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList,
            TextureManager* textureManager,
            UINT instanceCount);
        void SetLightingMode(LightingMode lightingMode);

        struct MeshResource {
            Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource;
            D3D12_VERTEX_BUFFER_VIEW vertexBufferView{};
            std::string textureFilePath;
            std::unique_ptr<MaterialConstantBuffer> materialBuffer;
            UINT vertexCount = 0;
        };

        std::vector<MeshResource> meshResources_;

    private:
        // mtlファイル内の全マテリアルを name -> MaterialData で返す（マルチマテリアル対応）
        static std::unordered_map<std::string, MaterialData> LoadMaterialTemplateFile(const std::string& directoryPath, const std::string& filename);
        Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(Microsoft::WRL::ComPtr<ID3D12Device> device, size_t sizeInBytes);

        ModelData modelData_;
    };
}
