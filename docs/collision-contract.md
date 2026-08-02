# Collision callback contract

Makoto Engine owns movement decisions but not scene geometry. Reliable behavior requires callbacks to
follow this contract.

## Capsule definition

- `position` is the capsule center.
- `height` is total end-to-end height, including hemispheres.
- The capsule axis is world Y.
- `radius > 0` and `height >= 2 × radius`.

## Sweep callback

`sweep_capsule(capsule, position, direction, distance)` must return the nearest blocking hit along the
normalized direction up to and including `distance`.

- Ignore the character's own collider.
- Apply the game's collision layers and trigger policy consistently.
- Return `hit = false` when there is no blocking contact.
- Return a finite non-negative distance no greater than the requested distance.
- Return a normalized surface normal pointing away from the obstacle.
- Initial overlaps belong in `overlap_capsule`; do not invent a negative sweep distance.
- Keep geometry and callback state unchanged for the duration of one motor update.

The contact point and collider ID are preserved for host diagnostics but do not affect the current
solver. IDs only need to be stable during one update.

## Overlap callback

`overlap_capsule` writes up to the provided result capacity and returns the number written. Each result
is a minimum translation direction pointing out of one overlapping collider and a positive depth.

Makoto Engine combines vectors and repeats the query up to `max_depenetration_iterations`. If the host
cannot calculate exact minimum translation vectors, use its native penetration/recovery API instead of
approximating from object centers; center vectors fail inside concave or thin geometry.

Returning no results is valid when the host guarantees that sweeps never begin overlapped, but it
removes recovery from spawning overlap and moving geometry.

## Failure handling

C++ callbacks are `noexcept`. The C ABI catches any exception that escapes a foreign callback and
returns `MAKOTO_ERROR_CALLBACK`; throwing across a native callback remains unsupported and should be
treated as a host bug. Avoid allocation and logging inside hot callbacks.

## Moving platforms

Transform the motor by the platform's resolved movement before its update, or include the platform
velocity as an impulse/velocity contribution in the host integration. Ensure all sweeps in that update
observe the same platform transform. Platform attachment and rotation policy are application-specific.
