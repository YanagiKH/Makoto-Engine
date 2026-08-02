# Getting started

## Coordinate and unit contract

Makoto Engine uses a right-handed or left-handed host coordinate system without conversion as long as
Y is up. Values are meters, seconds, meters per second, and degrees. `MotorSnapshot::position` is the
center of the total capsule, not its feet or owning transform origin.

The capsule height includes both hemispheres and must be at least twice its radius. If a host collider
has a local center, convert between its center and the owning transform before and after every update.

## Recommended update order

1. Read input and reduce it to one fixed-step `MotorInput`.
2. Apply queued impulses or hit reactions.
3. Update moving collision geometry in the host physics scene.
4. Call `CharacterMotor::update` with the fixed timestep.
5. place the host capsule at `snapshot.position`.
6. Copy animation values and one-shot events to the animation graph.
7. Apply `visual_height_offset` to the rendered child root only.

Do not update the same motor concurrently. Separate motors can update concurrently when the host
collision backend allows concurrent read queries; callbacks are synchronous and execute on the caller's
thread.

## Tuning order

1. Match capsule radius and height to the character's gameplay volume.
2. Tune walk, run, acceleration, deceleration, gravity, and jump on flat ground.
3. Set maximum slope from the game's traversal rules.
4. Set skin width to roughly 2–5% of capsule radius.
5. Set maximum step height slightly above the tallest intended riser.
6. Set step-down probe at least as large as maximum step height plus skin width.
7. Test low and high frame rates before reducing maximum substep distance or iteration limits.
8. Tune visual stair smoothing after physical traversal is stable.

## Motion events

Events are valid for the most recent update and reset at the next update. A single update can contain
more than one event when it uses substeps. Test bits rather than comparing the event word directly.

```cpp
if ((frame.events & makoto::MotionEventLanded) != 0U) {
    play_landing_effect();
}
```

## Hit reactions

`receive_hit` adds an impulse and temporarily prioritizes `HitReact`. Input control is reduced during
the reaction window but collision and gravity remain active. Supply `-1` for the configured default
duration, or use zero when only the hit event and impulse are needed.

## Teleportation and spawning

Teleportation intentionally does not query the world. The next update calls overlap recovery before
movement, allowing the host to return minimum translation vectors for accidental spawn overlap. For
large authoring errors, validate spawn volume in the host and choose a safe point instead of relying on
multiple recovery iterations.
