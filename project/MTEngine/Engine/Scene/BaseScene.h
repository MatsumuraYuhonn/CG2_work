#pragma once

namespace MTEngine {

    // SceneManagerが共通の方法で扱うゲームシーンの基底クラス。
    class BaseScene {
    public:
        virtual ~BaseScene() = default;

        virtual void Initialize() = 0;
        virtual void Update() = 0;
        virtual void Draw() = 0;
        virtual void Finalize() = 0;
    };

}
