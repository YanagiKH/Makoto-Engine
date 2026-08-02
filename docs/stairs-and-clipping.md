# Stairs and anti-clipping

## Step-up acceptance

A candidate step is accepted only when all of these conditions hold:

1. The grounded motor has meaningful horizontal displacement.
2. A low forward sweep hits a non-walkable face.
3. An upward sweep clears `max_step_height + step_search_overshoot`.
4. A raised forward sweep clears the intended horizontal displacement.
5. A downward sweep finds a normal within `max_slope_degrees`.
6. The resulting height is positive and no greater than the configured maximum.
7. The final capsule has no overlap.

This sequence prevents crossing a riser when there is a low ceiling, landing on an excessively steep
edge, or stepping into a second collider behind the tread.

## Step-down behavior

A grounded character probes down after horizontal movement. Small gaps use normal ground snap. A gap
larger than normal ground snap but no larger than the maximum step transition becomes `StairDown`.
Larger gaps are not snapped; the motor enters `Fall` and gravity takes over.

## Visual smoothing

Physical step movement is discrete so the capsule never intersects the riser. Makoto Engine adds the
opposite height delta to `animation.visual_height_offset`, then exponentially decays that value. Apply
it to a child visual root:

```text
Character collision root       <- exact snapshot.position
└── Visual root                <- local Y + visual_height_offset
    └── Skeleton and mesh
```

Never apply this offset to the physics collider or feed it back into the next motor position.

## Foot IK

Use `stair_weight`, `stair_direction`, `stride_phase`, and host raycasts from each foot to blend a
procedural foot-placement layer. The core does not prescribe a skeleton, so quadrupeds and non-humanoid
characters can use the same collision motor with different animation logic.

## Preventing tunneling

`max_substep_distance` limits displacement solved at once, and `max_substeps` caps worst-case work.
Choose the distance relative to the smallest blocking feature that must be respected. A value smaller
than the capsule radius is a useful starting point. Extremely high velocities beyond the capped total
coverage should be handled by a host teleport/trace policy rather than unbounded work in a frame.

## Common causes of visible clipping

| Symptom | Cause | Correction |
| --- | --- | --- |
| Feet cut through each riser | Collider root is visually interpolated | Smooth only the visual child root |
| Character enters a step under a ceiling | Host upward sweep ignores a layer | Use identical filters for every callback |
| Bounce while descending | Down probe is shorter than riser height | Increase `step_down_probe` within traversal rules |
| Sticks to shallow ramps | Incorrect or unnormalized hit normal | Return normalized outward surface normals |
| Tunnels during a hitch | Substep distance too high or cap too low | Reduce distance or raise bounded substeps |
| Spawned character remains inside geometry | No useful penetration vectors | Implement the host's native MTD/recovery query |
