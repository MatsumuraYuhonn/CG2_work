#pragma once

namespace MTEngine {
    class Input;
}

class GameOverScene {
public:
    void Initialize(MTEngine::Input& input);
    bool Update() const;
    void Draw() const;

private:
    MTEngine::Input* input_ = nullptr;
};

