# Godot integration

Use the stable C ABI in `include/makoto/makoto_engine.h` from a GDExtension, or use
`integrations/csharp/MakotoEngine.cs` in a .NET-enabled Godot project.

Map the callbacks as follows:

- `sweep_capsule`: `PhysicsDirectSpaceState3D.cast_motion` plus `get_rest_info`
- `overlap_capsule`: `PhysicsDirectSpaceState3D.intersect_shape` and each shape's recovery vector
- snapshot position: the global center of the character capsule
- `animation.visual_height_offset`: a local Y offset on the visual skeleton root only

Keep the collision capsule at the physical snapshot position. Apply visual stair smoothing to a
child `Node3D`; applying it to the collider would reintroduce stair clipping.
