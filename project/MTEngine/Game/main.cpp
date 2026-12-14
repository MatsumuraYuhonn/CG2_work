#include <memory>

#include "MTEngine/Game/ParticleEffectController.h"

int WINAPI WinMain(
    _In_ HINSTANCE,
    _In_opt_ HINSTANCE,
    _In_ LPSTR,
    _In_ int) {

    auto game = std::make_unique<MTEngine::GameApplication>();

    game->Initialize();
    game->Run();
    game->Finalize();

    return 0;
}
