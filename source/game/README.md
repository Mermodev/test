# game

Shared game code (not placeholder code).

## Hitbox.h
Every object has a `Hitbox`: one or more convex counter clockwise polygons in local space (origin = the owner's position, +x forward). A concave polygon given to `Hitbox::add` is split with the Math library's `Decompose`; invalid polygons are rejected and logged. `placed(Position, Facing)` mirrors for a left facing owner and moves to the world. `overlaps`, `penetration` (shortest push-out), `pushAlong` (push-out against the movement, used by physics), `contains`, `distance`, `bounds`. `Strike` is a damaging hitbox with damage, knockback, direction, team and swing id; `HitTracker` makes a swing hit once.
Used by: enemy body and attacks (`assets/test_enemy/enemies/knight/enemy.ini`, `hitbox = x y; x y; ...`), player body and attacks, level solids, physics, combat, renderer, AI coverage.

## enemy/
`Enemy.h`, `EnemyData.h` (data file: `[enemy]`, `[ai]`, `[move X]`, `[attack X]`), and `AI/`:

| File | Spec part |
| --- | --- |
| `AiParams.h` | parameter reference (`EnemyAi`), curves, player rules |
| `Rules.h` | parry/block/seepage, effective window, stagger potential, decay tables, `Meter` |
| `CellMapper.h` | rings x sectors grid, soft cell weights, cell samples |
| `CoverTable.h` | `cov(a, c)` from the attack hitbox polygons |
| `ModelStore.h` | player profile: tables with priors and back-off, timing skill, commit with forgetting, save/load |
| `ValueEngine.h` | `V` of attacks, wait, move, burst mode, windup cancel |
| `PolicyNet.h` | features, the 20165 weight network, `EAIN` file, NaN fallback |
| `Basket.h` | basket of attacks, softmax, water-filling |
| `Decider.h` | intent, dwell, noise, repetition, caps, off-script |
| `Perception.h` | `Percept` from the game, reaction delay ring buffer |
| `Brain.h` | ties it together, logs eligible observations, commits between fights, explain text |

`Combat.h` resolves a strike against the player's stance (parry window, block, hit, staggered triple damage) and against the enemy's own guard; the same code is used by the game and the simulator.

`train/`:
| File | Purpose |
| --- | --- |
| `Simulator.h` | headless fight, same `Enemy` and rules, scripted `SimPlayer` (parry, block, dodge, counter, stagger meter), styles and a random population |
| `Career.h`, `Trainer.h` | careers with a persistent profile, dataset recorder (`EAID`) |
| `Learner.h` | backprop of the decision network, Adam, Stage A distillation, Stage B PPO (GAE, clipping, critic, KL anchor annealed 1 to 0.1), career planning (style change 0.3, poisoner 0.1), held-out population (20%), selection metrics |
| `TrainPolicy.cpp` | `make train`: Stage A then Stage B then evaluation; writes `assets/test_enemy/policy.bin` only if the selection passes (always `.candidate`) |
| `TuneAi.cpp` | `make tune`: random search and hill climbing of the engine parameters in the simulator |
| `TrainData.cpp` | `make train-data`: exports the Stage A dataset for the optional Python trainer `tools/train_policy.py` |

Enemy types (one folder each in `assets/test_enemy/enemies`, `enemy.ini` + `sprite.spr`): knight (balanced), berserker (aggressive), warden (defensive), assassin (fast, jabs and dashes), brute (slow, heavy), duelist (precise thrusts, cautious). They share the learning values, the network and the profile format; they differ only in the aggressiveness curves `aCurve`/`cCurve` and in their attacks. Moves include dashes and jumps, attacks can `leap` and `advance`. The learned profile is saved after every fight to `saves/profile_<enemy>.txt` and loaded at the start.

Known gaps: the network has no priority over the analytic engine (the corridor limits it to +-0.5 reference damage); the training players are scripted, so what is learned is only as good as that population.

`Sprite.h` loads the text sprite sheets (palette, frames, animations) used to draw the enemies, see `source/enemy_temp/README.md` for the format. The decision network `policy.bin` was trained on the first three enemy types; `make train` now uses all six (not rerun).
