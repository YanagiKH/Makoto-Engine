# Engine integration

## Native C++

Include `makoto/makoto.hpp`, derive `makoto::CollisionWorld`, and link `Makoto::Engine`. This is the
lowest-overhead route and exposes the full typed C++ API.

## Stable C ABI

Include `makoto/makoto_engine.h`. Create one opaque `MakotoMotor` per character, keep callback function
pointers alive, update, copy the snapshot, and destroy the handle. Check every `MakotoResult`; detailed
thread-local error text is available from `makoto_last_error`.

At startup, verify `makoto_abi_version() == MAKOTO_ABI_VERSION` before calling the rest of the API. ABI
version changes are reserved for incompatible layout or calling-convention changes.

## C# integration

`integrations/csharp/MakotoEngine.cs` is a dependency-free P/Invoke wrapper with deterministic disposal
and delegate lifetime protection. Place the platform library where the .NET host resolves native
libraries:

- Windows: `makoto_engine.dll`
- Linux: `libmakoto_engine.so`
- macOS source build: `libmakoto_engine.dylib`

Callbacks receive an `IntPtr userData` for integrations that prefer `GCHandle` ownership. The supplied
Unity driver uses instance delegates and therefore does not need user data.

## Unity

The ready-to-use driver performs non-allocating capsule casts, excludes its own collider, obtains
penetration vectors through `Physics.ComputePenetration`, updates in `FixedUpdate`, and sends the
animation frame to named Animator parameters. Configure `VisualRoot` to keep physical and visual stair
motion separate.

## Unreal Engine

Use `UWorld::SweepSingleByChannel` with an `FCollisionShape` capsule. Add the owning actor to ignored
query parameters. Run the motor from a fixed physics step and copy outputs into an AnimInstance or a
thread-safe animation proxy.

## Godot

Use a GDExtension for the C ABI or the C# wrapper in a .NET project. Build a capsule shape query for
`PhysicsDirectSpaceState3D`, preserve the closest cast result, and use recovery data for overlaps. Move
the collision owner to the physical snapshot and offset a child `Node3D` for stair smoothing.

## Networking

Configuration, inputs, impulses, callback results, and fixed timestep determine motor decisions. For
client prediction, store position, velocity, motion timers, and animation phase from authoritative
snapshots, then replay inputs against an equivalent collision scene. Public save/restore state is a
planned extension; version 1.0 integrations can reconstruct with teleport and velocity while keeping
authoritative motion state in the host.
