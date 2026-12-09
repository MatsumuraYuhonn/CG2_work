#pragma once

#include <memory>

namespace MTEngine {
    class Input;
    class Renderer;
    class Sprite;
    class TextureManager;
}

class GameOverScene {
public:
    bool Initialize(
        MTEngine::Input& input,
        MTEngine::Renderer& renderer);
    bool Update() const;
    void Draw();

private:
    MTEngine::Input* input_ = nullptr;
    MTEngine::Renderer* renderer_ = nullptr;
    std::unique_ptr<MTEngine::Sprite> sprite_;
    std::unique_ptr<MTEngine::TextureManager> textureManager_;
};

