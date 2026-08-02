#include "makoto/character_motor.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace makoto {
namespace {

constexpr float kPi = 3.14159265358979323846F;

[[nodiscard]] bool finite_non_negative(float value) noexcept {
    return std::isfinite(value) && value >= 0.0F;
}

[[nodiscard]] Vec3 horizontal(const Vec3& value) noexcept { return {value.x, 0.0F, value.z}; }

} // namespace

bool MotorConfig::valid() const noexcept {
    return finite_non_negative(capsule.radius) && capsule.radius >= 0.01F &&
           finite_non_negative(capsule.height) && capsule.height >= capsule.radius * 2.0F &&
           finite_non_negative(walk_speed) && finite_non_negative(run_speed) &&
           run_speed >= walk_speed && finite_non_negative(crouch_speed) &&
           finite_non_negative(ground_acceleration) && finite_non_negative(ground_deceleration) &&
           finite_non_negative(air_acceleration) && finite_non_negative(air_control) &&
           air_control <= 1.0F && finite_non_negative(gravity) &&
           finite_non_negative(terminal_velocity) && finite_non_negative(jump_speed) &&
           finite_non_negative(max_step_height) && finite_non_negative(step_search_overshoot) &&
           finite_non_negative(step_down_probe) && finite_non_negative(ground_snap_distance) &&
           std::isfinite(max_slope_degrees) && max_slope_degrees > 0.0F &&
           max_slope_degrees < 89.9F && finite_non_negative(skin_width) &&
           skin_width < capsule.radius && finite_non_negative(min_move_distance) &&
           max_substep_distance > 0.0F && std::isfinite(max_substep_distance) &&
           finite_non_negative(landing_state_duration) && finite_non_negative(hit_react_duration) &&
           finite_non_negative(stair_visual_smoothing) && max_sweep_iterations > 0U &&
           max_depenetration_iterations > 0U && max_substeps > 0U;
}

CharacterMotor::CharacterMotor(MotorConfig config) noexcept
    : config_(config.valid() ? config : MotorConfig{}) {
    snapshot_.ground_normal = kUp;
}

bool CharacterMotor::set_config(const MotorConfig& config) noexcept {
    if (!config.valid()) {
        return false;
    }
    config_ = config;
    return true;
}

void CharacterMotor::teleport(const Vec3& position, bool clear_velocity) noexcept {
    if (!is_finite(position)) {
        return;
    }
    snapshot_.position = position;
    snapshot_.grounded = false;
    snapshot_.on_stairs = false;
    snapshot_.ground_normal = kUp;
    snapshot_.animation.visual_height_offset = 0.0F;
    if (clear_velocity) {
        snapshot_.velocity = {};
    }
}

void CharacterMotor::set_velocity(const Vec3& velocity) noexcept {
    if (is_finite(velocity)) {
        snapshot_.velocity = velocity;
    }
}

void CharacterMotor::add_impulse(const Vec3& impulse) noexcept {
    if (is_finite(impulse)) {
        snapshot_.velocity += impulse;
        if (impulse.y > 0.0F) {
            snapshot_.grounded = false;
        }
    }
}

void CharacterMotor::receive_hit(const Vec3& impulse, float reaction_seconds) noexcept {
    add_impulse(impulse);
    const float duration = reaction_seconds >= 0.0F ? reaction_seconds : config_.hit_react_duration;
    hit_timer_ = std::max(hit_timer_, std::max(duration, 0.0F));
    snapshot_.state = MotionState::HitReact;
    pending_events_ |= MotionEventHitStarted;
}

bool CharacterMotor::walkable(const Vec3& normal) const noexcept {
    const float minimum_up = std::cos(config_.max_slope_degrees * kPi / 180.0F);
    return dot(normalized_or(normal, kUp), kUp) >= minimum_up;
}

CharacterMotor::StepResult CharacterMotor::try_step(const CollisionWorld& world,
                                                     const Vec3& position,
                                                     const Vec3& horizontal_move) const noexcept {
    StepResult result{};
    const float move_distance = length(horizontal_move);
    if (move_distance <= config_.min_move_distance || config_.max_step_height <= 0.0F) {
        return result;
    }

    const Vec3 direction = horizontal_move / move_distance;
    const SweepHit low_hit = world.sweep_capsule(
        config_.capsule, position, direction, move_distance + config_.skin_width);
    if (!low_hit.hit || walkable(low_hit.normal)) {
        return result;
    }

    const float lift = config_.max_step_height + config_.step_search_overshoot;
    const SweepHit up_hit = world.sweep_capsule(config_.capsule, position, kUp, lift);
    if (up_hit.hit && up_hit.distance < lift - config_.skin_width) {
        return result;
    }

    const Vec3 lifted = position + kUp * lift;
    const SweepHit forward_hit =
        world.sweep_capsule(config_.capsule, lifted, direction, move_distance);
    if (forward_hit.hit && forward_hit.distance < move_distance - config_.skin_width) {
        return result;
    }

    const Vec3 advanced = lifted + direction * move_distance;
    const float down_distance = lift + config_.step_down_probe;
    const SweepHit down_hit =
        world.sweep_capsule(config_.capsule, advanced, kDown, down_distance);
    if (!down_hit.hit || !walkable(down_hit.normal)) {
        return result;
    }

    const float descent = std::max(0.0F, down_hit.distance - config_.skin_width);
    const Vec3 candidate = advanced + kDown * descent;
    const float step_height = candidate.y - position.y;
    if (step_height <= config_.skin_width ||
        step_height > config_.max_step_height + config_.step_search_overshoot) {
        return result;
    }

    std::array<Penetration, 16> overlaps{};
    if (world.overlap_capsule(config_.capsule, candidate, overlaps) > 0U) {
        return result;
    }

    result.accepted = true;
    result.position = candidate;
    result.height = step_height;
    return result;
}

Vec3 CharacterMotor::sweep_and_slide(const CollisionWorld& world, const Vec3& start,
                                     const Vec3& displacement) noexcept {
    Vec3 position = start;
    Vec3 remaining = displacement;

    for (std::uint32_t iteration = 0; iteration < config_.max_sweep_iterations; ++iteration) {
        const float distance = length(remaining);
        if (distance <= config_.min_move_distance) {
            break;
        }

        const Vec3 direction = remaining / distance;
        const SweepHit hit = world.sweep_capsule(config_.capsule, position, direction, distance);
        if (!hit.hit || hit.distance >= distance) {
            position += remaining;
            break;
        }

        const float safe_distance = std::clamp(hit.distance - config_.skin_width, 0.0F, distance);
        position += direction * safe_distance;
        const Vec3 normal = normalized_or(hit.normal, kUp);
        const float untraveled = std::max(0.0F, distance - safe_distance);
        remaining = project_on_plane(direction * untraveled, normal);

        const float velocity_into_surface = dot(snapshot_.velocity, normal);
        if (velocity_into_surface < 0.0F) {
            snapshot_.velocity -= normal * velocity_into_surface;
        }
    }

    return position;
}

Vec3 CharacterMotor::depenetrate(const CollisionWorld& world, const Vec3& original) noexcept {
    Vec3 position = original;
    std::array<Penetration, 16> overlaps{};

    for (std::uint32_t iteration = 0; iteration < config_.max_depenetration_iterations;
         ++iteration) {
        const std::size_t count =
            std::min(world.overlap_capsule(config_.capsule, position, overlaps), overlaps.size());
        if (count == 0U) {
            break;
        }

        Vec3 correction{};
        for (std::size_t index = 0; index < count; ++index) {
            if (!std::isfinite(overlaps[index].depth) || overlaps[index].depth <= 0.0F) {
                continue;
            }
            correction += normalized_or(overlaps[index].direction, kUp) *
                          (overlaps[index].depth + config_.skin_width);
        }

        if (length_squared(correction) <= config_.min_move_distance * config_.min_move_distance) {
            break;
        }
        position += correction;
        snapshot_.events |= MotionEventDepenetrated;
    }

    return position;
}

void CharacterMotor::probe_ground(const CollisionWorld& world, bool allow_snap) noexcept {
    const float probe_distance =
        allow_snap ? std::max(config_.ground_snap_distance, config_.step_down_probe)
                   : config_.skin_width * 2.0F;
    const SweepHit hit =
        world.sweep_capsule(config_.capsule, snapshot_.position, kDown, probe_distance);

    if (!hit.hit || !walkable(hit.normal)) {
        snapshot_.grounded = false;
        snapshot_.ground_normal = kUp;
        return;
    }

    const float drop = std::max(0.0F, hit.distance - config_.skin_width);
    const bool regular_snap = drop <= config_.ground_snap_distance;
    const bool stair_snap = allow_snap &&
                            drop <= config_.max_step_height + config_.step_search_overshoot;
    if (!regular_snap && !stair_snap) {
        snapshot_.grounded = false;
        snapshot_.ground_normal = kUp;
        return;
    }

    snapshot_.position += kDown * drop;
    snapshot_.grounded = true;
    snapshot_.ground_normal = normalized_or(hit.normal, kUp);
    if (snapshot_.velocity.y < 0.0F) {
        snapshot_.velocity.y = 0.0F;
    }

    if (stair_snap && !regular_snap && drop > config_.skin_width) {
        snapshot_.on_stairs = true;
        stair_sign_ = -1.0F;
        snapshot_.events |= MotionEventSteppedDown;
        snapshot_.animation.visual_height_offset += drop;
    }
}

void CharacterMotor::update_state(const MotorInput& input, float horizontal_speed,
                                  float delta_seconds, bool was_grounded) noexcept {
    state_timer_ = std::max(0.0F, state_timer_ - delta_seconds);
    hit_timer_ = std::max(0.0F, hit_timer_ - delta_seconds);

    if (!was_grounded && snapshot_.grounded) {
        snapshot_.events |= MotionEventLanded;
        snapshot_.state = MotionState::Land;
        state_timer_ = config_.landing_state_duration;
    }

    if (hit_timer_ > 0.0F) {
        snapshot_.state = MotionState::HitReact;
        return;
    }
    if (snapshot_.state == MotionState::Land && state_timer_ > 0.0F) {
        return;
    }
    if (!snapshot_.grounded) {
        snapshot_.state = snapshot_.velocity.y > 0.05F ? MotionState::Jump : MotionState::Fall;
        return;
    }
    if (snapshot_.on_stairs) {
        snapshot_.state = stair_sign_ >= 0.0F ? MotionState::StairUp : MotionState::StairDown;
        return;
    }
    if (input.crouch) {
        snapshot_.state = MotionState::Crouch;
        return;
    }
    if (horizontal_speed <= 0.05F) {
        snapshot_.state = MotionState::Idle;
    } else {
        snapshot_.state = input.run ? MotionState::Run : MotionState::Walk;
    }
}

void CharacterMotor::update_animation(float horizontal_speed, float delta_seconds) noexcept {
    AnimationFrame& animation = snapshot_.animation;
    animation.locomotion_speed =
        config_.run_speed > 0.0F ? clamp01(horizontal_speed / config_.run_speed) : 0.0F;
    animation.vertical_speed = snapshot_.velocity.y;
    const float weight_delta = delta_seconds * 14.0F;
    animation.grounded_weight =
        move_towards(animation.grounded_weight, snapshot_.grounded ? 1.0F : 0.0F, weight_delta);
    animation.stair_weight =
        move_towards(animation.stair_weight, snapshot_.on_stairs ? 1.0F : 0.0F, weight_delta);
    animation.stair_direction = move_towards(
        animation.stair_direction, snapshot_.on_stairs ? stair_sign_ : 0.0F, weight_delta);

    if (snapshot_.grounded && horizontal_speed > 0.05F) {
        const float stride_length = std::max(config_.capsule.radius * 4.0F, 0.25F);
        animation.stride_phase =
            std::fmod(animation.stride_phase + horizontal_speed * delta_seconds / stride_length, 1.0F);
    }
    if (config_.stair_visual_smoothing > 0.0F) {
        animation.visual_height_offset *=
            std::exp(-config_.stair_visual_smoothing * delta_seconds);
    }
    if (std::abs(animation.visual_height_offset) < 0.0001F) {
        animation.visual_height_offset = 0.0F;
    }
}

void CharacterMotor::update(const CollisionWorld& world, const MotorInput& input,
                            float delta_seconds) noexcept {
    snapshot_.events = pending_events_;
    pending_events_ = MotionEventNone;
    snapshot_.on_stairs = false;
    stair_sign_ = 0.0F;

    if (!std::isfinite(delta_seconds) || delta_seconds <= 0.0F || !is_finite(input.move)) {
        return;
    }

    const float bounded_delta = std::min(delta_seconds, 0.25F);
    const float predicted_distance =
        (length(snapshot_.velocity) + config_.run_speed) * bounded_delta;
    const auto requested_substeps = static_cast<std::uint32_t>(
        std::max(1.0F, std::ceil(predicted_distance / config_.max_substep_distance)));
    const std::uint32_t substeps = std::min(requested_substeps, config_.max_substeps);
    const float step_delta = bounded_delta / static_cast<float>(substeps);

    for (std::uint32_t substep = 0; substep < substeps; ++substep) {
        const bool was_grounded = snapshot_.grounded;
        snapshot_.position = depenetrate(world, snapshot_.position);

        Vec3 desired_direction = horizontal(input.move);
        const float input_magnitude = std::min(length(desired_direction), 1.0F);
        desired_direction = normalized_or(desired_direction) * input_magnitude;
        if (snapshot_.grounded) {
            desired_direction =
                normalized_or(project_on_plane(desired_direction, snapshot_.ground_normal)) *
                input_magnitude;
        }

        const float desired_speed =
            input.crouch ? config_.crouch_speed : (input.run ? config_.run_speed : config_.walk_speed);
        Vec3 target_horizontal_velocity = desired_direction * desired_speed;
        const Vec3 current_horizontal_velocity = horizontal(snapshot_.velocity);
        const bool has_input = length_squared(desired_direction) > 1.0e-6F;
        float acceleration = snapshot_.grounded
                                 ? (has_input ? config_.ground_acceleration
                                              : config_.ground_deceleration)
                                 : config_.air_acceleration * config_.air_control;
        if (hit_timer_ > 0.0F) {
            acceleration *= 0.25F;
            target_horizontal_velocity *= 0.25F;
        }
        const Vec3 next_horizontal = move_towards(current_horizontal_velocity,
                                                   target_horizontal_velocity,
                                                   acceleration * step_delta);
        snapshot_.velocity.x = next_horizontal.x;
        snapshot_.velocity.z = next_horizontal.z;

        const bool jump_this_step = input.jump_pressed && substep == 0U;
        if (jump_this_step && snapshot_.grounded && hit_timer_ <= 0.0F) {
            snapshot_.velocity.y = config_.jump_speed;
            snapshot_.grounded = false;
            snapshot_.events |= MotionEventJumped;
            snapshot_.state = MotionState::Jump;
        } else if (!snapshot_.grounded) {
            snapshot_.velocity.y = std::max(snapshot_.velocity.y - config_.gravity * step_delta,
                                            -config_.terminal_velocity);
        } else if (snapshot_.velocity.y < 0.0F) {
            snapshot_.velocity.y = 0.0F;
        }

        const Vec3 displacement = snapshot_.velocity * step_delta;
        const Vec3 horizontal_move = horizontal(displacement);
        const bool can_step = snapshot_.grounded && !jump_this_step && snapshot_.velocity.y <= 0.0F;
        const StepResult step =
            can_step ? try_step(world, snapshot_.position, horizontal_move) : StepResult{};

        if (step.accepted) {
            snapshot_.position = step.position;
            snapshot_.velocity.y = 0.0F;
            snapshot_.grounded = true;
            snapshot_.on_stairs = true;
            stair_sign_ = 1.0F;
            snapshot_.events |= MotionEventSteppedUp;
            snapshot_.animation.visual_height_offset -= step.height;
        } else {
            snapshot_.position = sweep_and_slide(world, snapshot_.position, displacement);
            const bool allow_snap = was_grounded && snapshot_.velocity.y <= 0.0F;
            probe_ground(world, allow_snap);
        }

        const float speed = length(horizontal(snapshot_.velocity));
        update_state(input, speed, step_delta, was_grounded);
        update_animation(speed, step_delta);
    }
}

const char* motion_state_name(MotionState state) noexcept {
    switch (state) {
    case MotionState::Idle:
        return "idle";
    case MotionState::Walk:
        return "walk";
    case MotionState::Run:
        return "run";
    case MotionState::Crouch:
        return "crouch";
    case MotionState::Jump:
        return "jump";
    case MotionState::Fall:
        return "fall";
    case MotionState::Land:
        return "land";
    case MotionState::HitReact:
        return "hit_react";
    case MotionState::StairUp:
        return "stair_up";
    case MotionState::StairDown:
        return "stair_down";
    }
    return "unknown";
}

} // namespace makoto
