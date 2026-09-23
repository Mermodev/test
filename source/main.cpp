#include "engine/Engine.h"
#include <iostream>

int main()
{
    Engine MainEngine;
    if(!MainEngine.initialize({320, 180}, "MyGame"))
    {
        std::cerr << "Failed to initialize MyGame.\n";
        return 1;
    }

    MainEngine.run();
    return 0;
}
