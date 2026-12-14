# enemy_temp

Temporary placeholder code for testing the enemy: X11 window, a small level, a player and the glue around them.
All files in this folder are temporary placeholders and are meant to be replaced by proper implementations later.

`Hitbox.h` is no longer here: it lives in `source/game/Hitbox.h` because the enemy needs it and may not use this folder.

**Rule:** nothing in `source/game/enemy` may include or use anything from this folder (`make check` verifies it).
This folder may use the enemy and the libraries in `source/lib`.

| File | Purpose |
| --- | --- |
| `Window.h` | X11 window (`GameWindow`): back buffer, drawing, keyboard state, PPM screenshot |
| `Input.h` | `Action` and `InputState`, no X11 inside |
| `Physics.h` | `Body` (with a `Hitbox` shape) and `StepBody` (gravity, push-out from solid hitboxes) |
| `Level.h` | level made of placed objects: `LoadLevel` (`assets/levels/*.dat`), `LoadObject` (`assets/objects/*.obj`), solids, one way tops, doors, named start points; also builds from text rows |
| `Player.h` | move, jump, light and heavy attack, dodge, parry, block, stagger meter, hurt |
| `World.h` | level + player + enemy, combat rules and the `Percept` given to the enemy, runs without a window |
| `Renderer.h` | draws the world with polygon hitboxes, HUD, debug overlay and the AI explain panel |
| `Game.h` | loop at a fixed 60 steps per second, keyboard input, `--demo` bot |
| `main.cpp` | command line: `--assets DIR --content DIR --level ID --enemy NAME --menu --size WxH --demo --debug --frames N --shot FILE.ppm --classic --profile FILE|none --network FILE` |
| `SmokeTest.cpp` | headless checks of the rules (`make test`) |

Build and run from the project root: `make`, `make run`, `make demo`, `make test`.
Keys: move A/D or arrows, jump W/Space, light J/Z, heavy K/X, dodge L/C/Shift, parry U/V/E, block I/B/Q, restart R, debug F1, quit Esc.

## Controls, menu and level (latest update)
- Mouse: left button = attack, right button = Sekiro style guard (tap = parry window, keep holding = block, release = end), middle button or K = heavy attack.
- Keys: A/D move, W/Space jump, S drop through a platform, Shift dodge, Esc pause menu, R restart, F1 debug view, F2/F3/F4 toggle info/warning/error logs, F11 full screen.
- `Menu.h`: the pause menu (keyboard and mouse). Options: resume, resolution, full screen, level (every `*.dat` in `assets/levels`), enemy type (every folder in `assets/test_enemy/enemies`), show debug info, log info/warnings/errors, restart, quit.
- Level: 96 x 24 tiles, bigger than the window; the camera follows the player. `=` tiles are one way platforms (jump up through them, hold Down to drop).
- The enemy navigates platforms: when the player stands on another level it jumps or drops along a route found over the surfaces in `Percept::surfaces`.
- Command line: `--menu` starts with the menu open, `--size WxH` sets the window size.
- Logging: `Debug.h` got `SetLogTypeEnabled`, `IsLogTypeEnabled`, `IsLogTypeCompiled`. The runtime toggle only mutes; a type compiled out with `NODEBUGINFO` / `NODEBUG_*` can never be turned on again.

## Levels, objects, sprites and doors (newest update)
- A level is a text file `assets/levels/<id>.dat` (the id is the file name). `[level]` has `name`, `size = columns rows` (tiles of 32 units), `enemy` (the enemy type of the level) and `background = r g b`. Then `place <object> <column> <row> [repeatX [repeatY]] [name=..] [to=<level id>] [spawn=<start name>]`.
- An object is `assets/objects/<name>.obj`: `kind` (solid, platform, portal, playerStart, enemyStart, decor), `size` in tiles, `color`, `edge`, `thickness`. Add a level or an object by adding a file, nothing is compiled in. The levels are `l1_training` (knight), `l2_crypt` (assassin) and `l3_tower` (brute); the door at the end of every level leads to the next one (the tower's top door leads back to the training ground).
- Doors: stand in a door and press F or Enter. The player enters the other level at the start object named by `spawn=` (default `start`). The enemy of a level is the one it names; the menu can switch the enemy or the level at any time.
- Enemies live in `assets/test_enemy/enemies/<name>/` (`enemy.ini` + `sprite.spr`). Six exist: knight, berserker, warden, assassin, brute, duelist. They share every learning value and the network and differ in aggressiveness curves, attacks and look.
- Sprites: text files read by `source/game/Sprite.h` (`LoadSprite`): a palette, frames drawn with letters and animations (`idle walk jump windup attack recovery hurt stunned dead`). `tools/make_enemy_assets.py` generated the placeholders; edit the `.spr` files by hand or replace the generator.
- Player: a parry or a dodge can cancel the recovery of an attack, a missed parry is shorter and can be cancelled into an attack or a dodge, being parried only stuns for 0.1 s, attacks and parries work in the air and keep the momentum. The dodge is longer (about 125 units).
- Enemy: the drop from a platform edge no longer gets stuck (it used to count as standing until its whole body left the platform); dashes are longer (210 units).
