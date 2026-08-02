![Makoto Engine](docs/assets/makoto-engine-logo.svg)

[![CI](https://github.com/YanagiKH/Makoto-Engine/actions/workflows/ci.yml/badge.svg)](https://github.com/YanagiKH/Makoto-Engine/actions/workflows/ci.yml)
[![CodeQL](https://github.com/YanagiKH/Makoto-Engine/actions/workflows/codeql.yml/badge.svg)](https://github.com/YanagiKH/Makoto-Engine/actions/workflows/codeql.yml)
[![Release](https://img.shields.io/github/v/release/YanagiKH/Makoto-Engine?display_name=tag&sort=semver)](https://github.com/YanagiKH/Makoto-Engine/releases)
[![License: MIT](https://img.shields.io/badge/license-MIT-24d6f4.svg)](LICENSE)

<img width="1672" height="941" alt="Makoto" src="https://github.com/user-attachments/assets/b728e5f7-b34a-4682-882b-c681fa275cde" />

Makoto Engine is a production-oriented, engine-independent 3D character motion and collision motor.
It provides the difficult physical layer—continuous capsule movement, stair traversal, slope handling,
grounding, hit response, and penetration recovery—while the host game engine keeps ownership of scene
queries, animation clips, input, rendering, and networking.

The core is dependency-free C++20 with a versioned C ABI. It can be embedded in Unity, Unreal Engine,
Godot, a proprietary engine, simulation software, or a standalone native application.

## Why Makoto Engine

- **Complete base motion:** idle, walk, run, crouch, jump, fall, land, and hit reaction states.
- **Natural stairs:** dedicated low-riser detection, clearance testing, walkable landing checks, smooth
  ascent/descent output, and no collider interpolation through the tread.
- **Anti-clipping:** bounded substeps, continuous capsule sweeps, iterative sweep-and-slide, skin width,
  slope filtering, and host-supplied minimum translation vectors for overlap recovery.
- **Animation-ready:** normalized speed, vertical speed, grounded/stair weights, stair direction, stride
  phase, motion events, and a visual height offset ready for any animation graph.
- **Engine-independent:** implement two collision callbacks or derive one small C++ interface; Makoto
  Engine never assumes a renderer, scene graph, input system, or asset format.
- **Portable:** tested on Windows and Linux as shared and static libraries, with C, C++, and C# access.
- **Safe boundaries:** no exception crosses the C ABI, no runtime allocation occurs in the normal motor
  update, and every collision loop has a hard configurable iteration limit.

## Motion model

![Makoto Engine motion states](docs/assets/motion-states.svg)

`MotorSnapshot` is the single frame result. Physics state is intentionally separate from animation
assets: `state` selects the broad action, `events` drive one-shot transitions, and `animation` supplies
blend values. The same motor can therefore drive humanoids, creatures, robots, or stylized rigs.

## Stair traversal

![Makoto Engine three-phase stair solver](docs/assets/stairs-solver.svg)

Makoto Engine never teleports blindly onto a step. It first confirms that the low forward sweep hit a
non-walkable riser, checks vertical clearance, checks forward clearance at the raised position, sweeps
down onto a walkable tread, and finally rejects the candidate if it overlaps anything. Descent uses a
bounded downward probe rather than gravity-only movement, preventing visible bouncing on each tread.

The collision capsule moves to the proven physical position immediately. Only the rendered skeleton
root receives `animation.visual_height_offset`, which exponentially returns to zero. This keeps the
collider authoritative and prevents the common mistake of smoothing it through stair geometry.

Read [Stairs and anti-clipping](docs/stairs-and-clipping.md) for tuning and edge cases.

## Collision pipeline

![Makoto Engine anti-penetration pipeline](docs/assets/anti-penetration.svg)

Large frame displacement is divided into bounded substeps. Within each substep, the motor moves up to
the first capsule contact, preserves a configurable skin width, projects the remaining displacement
onto the contact plane, and repeats. Before movement, overlap callbacks provide minimum translation
vectors to recover safely from moving geometry, spawning overlap, or numerical drift.

## Quick start

### 1. Install

Choose any supported route.

#### Windows setup

Download `Makoto-Engine-<version>-Windows-x64-Setup.exe` from
[Releases](https://github.com/YanagiKH/Makoto-Engine/releases), run it, and optionally add
`Makoto Engine/bin` to `PATH`. The installer includes the shared library, headers, CMake package,
integration adapters, documentation, diagnostic CLI, and an uninstaller.

#### Linux setup

```bash
chmod +x Makoto-Engine-1.0.0-Linux-x86_64.run
sudo ./Makoto-Engine-1.0.0-Linux-x86_64.run
makoto-doctor doctor
```

Use a user-owned prefix without `sudo`, or remove that installation later:

```bash
./Makoto-Engine-1.0.0-Linux-x86_64.run --prefix "$HOME/.local"
./Makoto-Engine-1.0.0-Linux-x86_64.run --prefix "$HOME/.local" --uninstall
```

#### CMake FetchContent

```cmake
include(FetchContent)
FetchContent_Declare(
    makoto_engine
    GIT_REPOSITORY https://github.com/YanagiKH/Makoto-Engine.git
    GIT_TAG v1.0.0
    GIT_SHALLOW TRUE)
set(MAKOTO_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(MAKOTO_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(makoto_engine)

target_link_libraries(your_character_system PRIVATE Makoto::Engine)
```

#### Installed CMake package

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
cmake --install build --config Release --prefix /desired/prefix
```

```cmake
find_package(MakotoEngine 1 CONFIG REQUIRED)
target_link_libraries(your_character_system PRIVATE Makoto::Engine)
```

#### Git submodule

```bash
git submodule add https://github.com/YanagiKH/Makoto-Engine.git external/makoto-engine
```

```cmake
set(MAKOTO_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(MAKOTO_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(external/makoto-engine)
target_link_libraries(your_character_system PRIVATE Makoto::Engine)
```

#### vcpkg overlay port

```bash
git clone https://github.com/YanagiKH/Makoto-Engine.git
vcpkg install makoto-engine --overlay-ports=Makoto-Engine/packaging/vcpkg
```

#### Conan 2

```bash
git clone https://github.com/YanagiKH/Makoto-Engine.git
cd Makoto-Engine
conan create . --build=missing
```

```python
def requirements(self):
    self.requires("makoto-engine/1.0.0")
```

### 2. Connect collision queries

Derive `makoto::CollisionWorld` and map two operations to the host engine:

```cpp
#include <makoto/makoto.hpp>

class GameWorld final : public makoto::CollisionWorld {
public:
    makoto::SweepHit sweep_capsule(
        const makoto::Capsule& capsule,
        const makoto::Vec3& position,
        const makoto::Vec3& direction,
        float distance) const noexcept override;

    std::size_t overlap_capsule(
        const makoto::Capsule& capsule,
        const makoto::Vec3& position,
        std::span<makoto::Penetration> results) const noexcept override;
};
```

`sweep_capsule` returns the nearest hit. `overlap_capsule` returns minimum translation direction/depth
pairs. Both are synchronous, use meters, use a normalized direction, and treat `position` as the
capsule center. See the exact [collision callback contract](docs/collision-contract.md).

### 3. Update the character

```cpp
GameWorld world;
makoto::CharacterMotor character;
character.teleport({0.0F, 0.9F, 0.0F});

makoto::MotorInput input{};
input.move = {camera_right_input, 0.0F, camera_forward_input};
input.run = run_held;
input.jump_pressed = jump_pressed_this_frame;

character.update(world, input, fixed_delta_seconds);
const makoto::MotorSnapshot& frame = character.snapshot();

set_capsule_center(frame.position);
set_animation_speed(frame.animation.locomotion_speed);
set_visual_root_y(frame.animation.visual_height_offset);
```

Use a fixed timestep when possible. Normalize input only if its magnitude exceeds one; Makoto Engine
preserves analog magnitude below one. Consume `jump_pressed` for one update rather than holding it.

## Default configuration

All units are meters and seconds. The world is Y-up.

| Setting | Default | Purpose |
| --- | ---: | --- |
| Capsule radius / height | 0.35 / 1.80 | Total upright collision capsule dimensions |
| Walk / run / crouch speed | 2.4 / 5.8 / 1.5 | Target horizontal speeds |
| Ground acceleration / deceleration | 28 / 36 | Responsive motion without velocity discontinuities |
| Air acceleration / control | 8 / 0.45 | Limited airborne steering |
| Gravity / terminal velocity | 24 / 45 | Stable vertical motion |
| Jump speed | 7.0 | Initial upward velocity |
| Maximum step height | 0.38 | Highest accepted vertical tread transition |
| Step-down probe | 0.48 | Bounded descent search distance |
| Ground snap distance | 0.16 | Small surface following distance |
| Maximum slope | 48° | Minimum walkable surface normal |
| Skin width | 0.02 | Separation retained from contacts |
| Maximum substep distance | 0.20 | Anti-tunneling movement bound |
| Sweep / depenetration loops | 6 / 4 | Hard iteration safety limits |
| Maximum substeps | 8 | Maximum work per update |

`MotorConfig::valid()` checks all invariants. The C API returns `MAKOTO_ERROR_INVALID_CONFIG` rather
than accepting unsafe dimensions or iteration counts.

## Animation output

| Field | Range / unit | Intended use |
| --- | --- | --- |
| `locomotion_speed` | 0–1 | Idle/walk/run blend tree |
| `vertical_speed` | m/s | Jump/fall blend and landing intensity |
| `grounded_weight` | 0–1 | Smooth grounded/airborne layer weight |
| `stair_weight` | 0–1 | Stair locomotion or foot-IK layer weight |
| `stair_direction` | -1–1 | Downstairs/upstairs directional blend |
| `stride_phase` | 0–1 | Foot placement, sound, and procedural IK phase |
| `visual_height_offset` | meters | Local offset for the render root, never the collider |

The engine outputs no skeleton-specific data. Different rigs can map the same values to Mecanim,
Animation Blueprints, AnimationTree, motion matching, or custom procedural animation.

## Integration guides

- [Unity ready-to-use driver](integrations/unity/README.md)
- [Godot GDExtension and C# mapping](integrations/godot/README.md)
- [Unreal Engine callback mapping](integrations/unreal/README.md)
- [Stable C# P/Invoke wrapper](integrations/csharp/MakotoEngine.cs)
- [General integration guide](docs/integration.md)
- [Getting started and tuning](docs/getting-started.md)

## Build and verify

```bash
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Linux sanitizer run:

```bash
cmake --preset sanitizers
cmake --build --preset sanitizers
ctest --preset sanitizers
```

Every pull request builds shared and static libraries on Windows and Linux, compiles the public header
as C11, treats C++ warnings as errors, runs behavior and installed-package tests, validates workflows
and Markdown, and runs dependency review. CodeQL is used when GitHub Advanced Security is available;
private repositories receive a strict GCC static-analyzer fallback. Address/undefined-behavior
sanitizers add runtime coverage. Tagged versions must build and test both setup packages before the
release job can publish them.

## Scope and guarantees

Makoto Engine guarantees deterministic motor decisions for the same configuration, input, timestep,
and callback results. Collision accuracy still depends on the host engine returning correct nearest
sweeps and penetration vectors. Moving-platform velocity, networking reconciliation, navigation, foot
IK, ragdolls, and animation assets remain application-level systems by design.

The test suite covers the core behavior and release artifacts, but no software can promise the absence
of every defect on every host physics backend. Report reproducible failures through
[GitHub Issues](https://github.com/YanagiKH/Makoto-Engine/issues) or use the private process in
[SECURITY.md](SECURITY.md) for vulnerabilities.

## License

Makoto Engine is available under the [MIT License](LICENSE).
