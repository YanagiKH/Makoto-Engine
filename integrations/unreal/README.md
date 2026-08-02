# Unreal Engine integration

Link `makoto_engine` from a game module and include `makoto/makoto_engine.h`, or derive a thin
adapter directly from `makoto::CollisionWorld`.

Recommended callback mapping:

- `sweep_capsule`: `UWorld::SweepSingleByChannel` with `FCollisionShape::MakeCapsule`
- `overlap_capsule`: `UWorld::OverlapMultiByChannel`, followed by MTD queries
- fixed update: an async physics tick or a fixed-step game subsystem
- movement output: update the actor from `MakotoMotorSnapshot.position`
- animation output: copy the `MakotoAnimationFrame` fields into the AnimInstance

Exclude the owning actor from `FCollisionQueryParams`. The position passed by Makoto Engine is the
capsule center, and the capsule height is the total end-to-end height.
