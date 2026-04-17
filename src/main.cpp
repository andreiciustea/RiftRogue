#include <iostream>

#include "core/Game.h"

int main(int argc, char* argv[])
{
    // SDL_main
    (void)argc;
    (void)argv;

    Game game;

    if (!game.initialize("RiftRogue", 1280, 720))
    {
        std::cerr << "Failed to initialize RiftRogue.\n";
        return 1;
    }

    game.run();
    return 0;
}
