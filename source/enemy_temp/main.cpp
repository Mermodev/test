// Temporary placeholder for testing the enemy.
// It is not final code and is meant to be replaced by a proper implementation later. The enemy must not depend on it.
#include <string>
#include <cstdlib>
#include "../lib/Math/Math.h"
#include "Game.h"

/**
 * Usage: test_enemy [--assets DIR] [--demo] [--debug] [--frames N] [--shot FILE.ppm]
 *   --assets DIR   folder with the enemies (enemies/<name>/enemy.ini and sprite.spr) and the network (default assets/test_enemy)
 *   --content DIR  folder with levels/*.dat and objects/*.obj (default assets)
 *   --level ID     level to start in, the file name of a level without .dat (default: the first one)
 *   --demo         a simple bot plays instead of the keyboard
 *   --debug        start with hitboxes and states visible
 *   --menu         start with the pause menu open
 *   --size WxH     window size, for example 1280x720
 *   --frames N     stop after N fixed steps
 *   --shot FILE    write the last frame as a PPM image when the run ends
 *   --enemy NAME   enemy type (a folder in assets/test_enemy/enemies), default the one the level names
 *   --classic      the enemy uses the old weighted random attack choice instead of the adaptive brain
 *   --profile FILE learned player profile (default saves/profile_<enemy>.txt, read at the start, written after every fight; "none" turns it off)
 *   --network FILE decision network weights (EAIN file), without it the analytic engine decides alone
 */
int main(int argc, char** argv){
  GameOptions Options;
  for(int i = 1; i < argc; i++){
    string Arg = argv[i];
    bool HasNext = i + 1 < argc;
    if(Arg == "--demo")
      Options.demo = true;
    else if(Arg == "--debug")
      Options.debug = true;
    else if(Arg == "--menu")
      Options.menu = true;
    else if(Arg == "--size" && HasNext)
      sscanf(argv[++i], "%dx%d", &Options.width, &Options.height);
    else if(Arg == "--assets" && HasNext)
      Options.assets = argv[++i];
    else if(Arg == "--content" && HasNext)
      Options.content = argv[++i];
    else if(Arg == "--level" && HasNext)
      Options.level = argv[++i];
    else if(Arg == "--frames" && HasNext)
      Options.maxFrames = atoi(argv[++i]);
    else if(Arg == "--shot" && HasNext)
      Options.shot = argv[++i];
    else if(Arg == "--enemy" && HasNext)
      Options.enemy = argv[++i];
    else if(Arg == "--classic")
      Options.ai = false;
    else if(Arg == "--profile" && HasNext)
      Options.profile = argv[++i];
    else if(Arg == "--network" && HasNext)
      Options.network = argv[++i];
    else
      LogWarning("main.cpp", "main(int, char**)", "Unknown or incomplete argument, ignored.", {MakeVar("argument", Arg)});
  }
  Game Test(Options);
  return Test.run();
}
