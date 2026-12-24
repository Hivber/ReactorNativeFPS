# NPC AI and animation component audit

Audit baseline: `ui/pubg-mobile-inspired-overhaul` at `1570130f8bf2e0d9f3e658a5c9d2ea45ee94aad2`.

## Existing animal AI

The current animal implementation lives in `reactor_native.cpp`. It owns spawning, perception thresholds, state transitions, steering, separation, world-edge handling, attack cooldowns, player damage, and animation-speed selection. The fixed simulation step calls `updateAnimals()`.

Existing behavior:
- passive species flee inside a perception radius, with hysteresis and a wider radius after provocation;
- predator species chase inside a species-specific radius, also with hysteresis;
- animals return toward their spawn/home point after exceeding their territory radius;
- idle animals select bounded random wander targets and pause between targets;
- local separation and soft world-edge steering are applied before turning and movement.

Important limitation: movement is direct 2D steering. A repository-wide native-source scan found no Recast/Detour API calls (`rcBuild*`, `dtNavMesh*`, `dtNavMeshQuery*`, or `dtCrowd*)). Recast and Detour are linked in CMake, but they are not currently providing runtime navigation. Obstacles therefore do not receive proper path planning from those libraries.

## Completed first extraction

`animal_ai.h/.cpp` now contains a pure perception/state-selection policy. It has no JNI, Filament, Jolt, global world state, allocation, or rendering dependencies. `reactor_native.cpp` delegates awareness thresholds and hysteresis to this module while retaining movement, combat side effects, separation, and world interaction.

Regression cases are in `app/src/test/cpp/animal_ai_test.cpp`:
- passive flee enter/exit hysteresis;
- provocation-expanded flee range;
- predator chase enter/exit hysteresis;
- territory return overriding combat awareness.

This is a first boundary extraction, not a complete NPC rewrite. The next safe extraction is a navigation/steering interface that accepts a desired destination and returns a collision-aware movement direction.

## BehaviorTree.CPP integration prototype

Candidate: BehaviorTree.CPP 4.11.2, pinned to commit `4a4d1ca18c2fba690e950ec2ef0a883c49162346` (MIT).

The integration branch now uses BehaviorTree.CPP 4.11.2, pinned to commit `4a4d1ca18c2fba690e950ec2ef0a883c49162346`. The native CMake target builds it statically and disables Groot2, SQLite logging, examples, tests, and command-line tools. Vendored dependencies are used.

Verified so far:
- Android NDK 27.2 `arm64-v8a` static library build passed.
- A minimal BehaviorTree.CPP API consumer linked as an Android ARM64 executable.
- The integration branch adds `AnimalBehaviorTree`, a reusable high-level selector with return-home, flee, chase, and idle branches. The existing pure perception policy remains the source of thresholds and hysteresis; the tree owns branch priority and selected mode.
- Host regression tests exercise all branches and repeated tree ticks; CI is running for this integration branch.

This is a feature-branch integration prototype, not yet merged into `ui/pubg-mobile-inspired-overhaul`. It is not yet validated on the user's Android device.

Proposed NPC tree responsibilities:
1. update perception and target confidence;
2. select return-home, flee, chase, attack, or wander branch;
3. request a navigation path when the target is not directly reachable;
4. execute movement through the existing Jolt character/world boundary;
5. abort or replan when target, health, or navigation state changes.

Do not put per-frame physics integration or rendering work inside behavior-tree nodes. Tick the tree at a bounded AI cadence and keep Jolt movement on the simulation thread.

## Animation runtime decision

The current Android renderer already imports Filament gltfio `Animator`. Animal instances call `applyAnimation(0, time)` and `updateBoneMatrices()`; the current animal path selects the first clip rather than implementing a full locomotion blend graph.

The project also contains:
- `VRMAPlaybackRuntime.java`: loads VRMA clips, maps humanoid bones, retargets sampled transforms to the target VRM, and applies animation on the render thread;
- `VRMSpringBoneRuntime.java`: simulates VRM secondary motion after animation sampling.

ozz-animation is therefore not a drop-in replacement for missing functionality. It would overlap the existing gltfio playback path and require a separate GLB/ozz conversion and Filament skeleton-palette bridge. Reconsider it only if a measured need remains for animation blending, retargeting, or runtime features that the current Filament path cannot provide. No ozz dependency is added at this stage.

## Remaining acceptance gates

- [x] BehaviorTree.CPP static library builds with Android NDK `arm64-v8a`.
- [x] A minimal BehaviorTree.CPP API consumer links for Android ARM64.
- [x] Animal awareness unit tests pass.
- [x] Host behavior-tree branch tests pass on the integrated tree.
- [ ] Game branch Android CI builds an APK with BehaviorTree.CPP linked.
- [ ] Complete NPC navigation: Recast/Detour navmesh generation, path queries, obstacle avoidance, and Jolt-safe movement.
- [ ] Runtime validation confirms patrol, flee, chase, attack, disengage, and return-home behavior in-game.
- [ ] Performance capture on Android confirms bounded AI tick cost and no new frame-time spikes.
- [ ] Animation comparison uses the same GLB clips and target skeleton before any ozz decision.

No candidate is described as formally integrated until all applicable gates pass.
