# Implementation Plan

## Rules

- Prefer C++17 unless C++20 materially simplifies a system.
- Compile with G++ during development.
- Keep third-party runtime libraries out of the project unless explicitly approved.
- Platform APIs are allowed only as the unavoidable bridge for window creation, presenting pixels and audio-device access. All engine logic is ours.
- Game coordinates use 1 unit = 1 logical game pixel.
- Use a configurable virtual resolution and integer scaling.
- Use degrees for public angle APIs.
- Origins are moved; local polygon/hitbox geometry remains constant.
- Variables and parameters: PascalCase.
- Object/instance names: PascalCase_With_Underscores.
- Functions: camelCase.
- Types/classes/structs: PascalCase.
- Constants: CAPITAL_CASE.
- Short-lived temporaries may use names such as Curr, Temp, Ans, Arr.

## Suggested order

1. Platform window creation and event pump.
2. Software pixel framebuffer + integer scaling.
3. Renderer primitives.
4. Image decoding and texture representation.
5. Audio device output and WAV/OGG decoding.
6. Math/vector/geometry.
7. Bounding-box broad phase.
8. Polygon clipping and convex decomposition.
9. Hitbox interaction lists.
10. Fixed-timestep physics.
11. Player movement.
12. Attack phases.
13. Parry/deflect/down phase.
14. Enemy data loading.
15. Enemy movement capabilities.
16. Zone map generation.
17. Player zone coverage.
18. Attack zone coverage.
19. Score calculation and BASIS normalization to [0,1].
20. Attack basket.
21. Shared enemy learning.
22. Persistent save data and learning reset.
23. Environment object/level loading.
24. Camera and pixel-perfect rendering.
25. Debug overlays.
26. UI.

## Important algorithms and targets

### Bounding-box rejection
TIME: O(1)
Use before expensive polygon work.

### Convex polygon intersection
ALGORITHM: Separating Axis Theorem.
TIME: O(N+M) per pair.

### Convex polygon clipping
ALGORITHM: Sutherland-Hodgman.
TIME: O(N*M).

### Polygon area
ALGORITHM: Shoelace formula.
TIME: O(N).

### Concave polygon decomposition
Target ALGORITHM: ear clipping or another simple-polygon convex decomposition.
Target TIME: O(N^2).
Do not accidentally implement a slower general-purpose method unless needed.

### Concave collision
Broad phase first, then convex pieces.
Target practical cost: proportional to the number of decomposition pieces, with O(1) AABB rejection per pair.

### Zone coverage
For each candidate zone:
1. AABB reject.
2. Clip/intersect geometry.
3. Divide intersection area by zone area.

Worst-case TIME: O(Z*N*M), but optimize common cases aggressively.

### Attack scoring
TIME: O(Z*A) for Z zones and A attacks when coverage is already prepared.
Scores must be normalized to [0,1].

### Attack basket
Filling is intentionally done only when empty or explicitly cleared.
Do not refill after every attack.

## Rendering architecture

Game renders to a logical pixel framebuffer, then presents using integer scaling.

Pixel snapping is configurable.

Do not interpolate pixel art.

## Learning

All enemies of the same game share one BehaviourMemory.

Record:
- Player hit
- Player parried
- Enemy hit
- Enemy parried

Learning persists through saves.

A word/option-controlled reset returns shared memory to base data.

## Notes

This scaffold contains declarations only. Implementation is deliberately left as the challenge.
