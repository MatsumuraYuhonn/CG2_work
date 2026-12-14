#pragma once

#include <memory>
#include <string>

#include "MTEngine/Engine/Scene/BaseScene.h"

namespace MTEngine {

    // ゲーム固有のシーン生成をSceneManagerから分離するための基底クラス。
    class BaseSceneFactory {
    public:
        virtual ~BaseSceneFactory() = default;

        virtual std::unique_ptr<BaseScene> CreateScene(
            const std::string& sceneName) = 0;
    };

}
