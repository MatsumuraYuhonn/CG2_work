#pragma once
#include <d3d12.h>
#include <wrl.h>
#include "Sprite.h"

namespace MTEngine {

    struct DirectionalLight {
        Vector4 color;
        Vector3 direction;
        float intensity;
    };

    struct PointLight {
        Vector4 color;
        Vector3 position;
        float intensity;
    };

    struct CameraForGPU {
        Vector3 worldPosition;
        float padding;
    };

}

// 定数バッファの基底クラス。リソースの作成とマッピングを管理する
namespace MTEngine {

    class ConstantBuffer {
    public:
        ConstantBuffer();
        virtual ~ConstantBuffer();

        ConstantBuffer(const ConstantBuffer&) = delete;
        ConstantBuffer& operator=(const ConstantBuffer&) = delete;

        // GPU上の仮想アドレスを取得
        D3D12_GPU_VIRTUAL_ADDRESS GetGPUVirtualAddress() const;

        // リソース本体を取得
        ID3D12Resource* GetResource() const;

    protected:
        // 初期化処理（内部用）
        bool InitializeInternal(Microsoft::WRL::ComPtr<ID3D12Device> device, size_t sizeInBytes);
        // マッピング解除
        void Unmap();

        Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
        void* mappedData_;
    };

    class CameraConstantBuffer : public ConstantBuffer {

    public:

        bool Initialize(Microsoft::WRL::ComPtr<ID3D12Device> device);

        CameraForGPU* operator->() {
            return reinterpret_cast<CameraForGPU*>(mappedData_);
        }
        
        const CameraForGPU* operator->() const {
            return reinterpret_cast<const CameraForGPU*>(mappedData_);
        }

    };

    struct Material;

    // マテリアル用定数バッファ
    class MaterialConstantBuffer : public ConstantBuffer {
    public:
        bool Initialize(Microsoft::WRL::ComPtr<ID3D12Device> device);

        Material* operator->() { return reinterpret_cast<Material*>(mappedData_); }
        const Material* operator->() const { return reinterpret_cast<const Material*>(mappedData_); }
    };

    struct TransformationMatrix;

    // 変換行列用定数バッファ
    class TransformationMatrixConstantBuffer : public ConstantBuffer {
    public:
        bool Initialize(Microsoft::WRL::ComPtr<ID3D12Device> device);

        TransformationMatrix* operator->() { return reinterpret_cast<TransformationMatrix*>(mappedData_); }
        const TransformationMatrix* operator->() const { return reinterpret_cast<const TransformationMatrix*>(mappedData_); }
    };

    // 平行光源用定数バッファ
    class DirectionalLightConstantBuffer : public ConstantBuffer {
    public:
        bool Initialize(Microsoft::WRL::ComPtr<ID3D12Device> device);

        DirectionalLight* operator->() { return reinterpret_cast<DirectionalLight*>(mappedData_); }
        const DirectionalLight* operator->() const { return reinterpret_cast<const DirectionalLight*>(mappedData_); }
    };


    class PointLightConstantBuffer : public ConstantBuffer {
    public: 

        bool initialize(Microsoft::WRL::ComPtr<ID3D12Device> device);

		PointLight* operator->() {
            return reinterpret_cast<PointLight*>(mappedData_); 
        }

        const PointLight* operator->() const {
			return reinterpret_cast<const PointLight*>(mappedData_);

        }

    };

}
