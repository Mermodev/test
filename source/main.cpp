#include "engine/Engine.h"

int main()
{
    Engine Game_Engine;

    if (!Game_Engine.initialize())
        return 1;

    Game_Engine.run();
    Game_Engine.shutdown();

    return 0;
}
