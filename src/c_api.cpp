#include "makoto/makoto_engine.h"

#include "makoto/character_motor.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <new>
#include <span>

struct MakotoMotor {
    explicit MakotoMotor(const makoto::MotorConfig& config) : implementation(config) {}
    makoto::CharacterMotor implementation;
};

namespace {

thread_local const char* g_last_error = "";

[[nodiscard]] makoto::Vec3 to_cpp(MakotoVec3 value) noexcept {
    return {value.x, value.y, value.z};
}

[[nodiscard]] MakotoVec3 to_c(const makoto::Vec3& value) noexcept {
    return {value.x, value.y, value.z};
}

[[nodiscard]] makoto::Capsule to_cpp(MakotoCapsule value) noexcept {
    return {value.radius, value.height};
}

[[nodiscard]] MakotoCapsule to_c(const makoto::Capsule& value) noexcept {
    return {value.radius, value.height};
}

[[nodiscard]] makoto::MotorConfig to_cpp(const MakotoMotorConfig& value) noexcept {
    makoto::MotorConfig config{};
    config.capsule = to_cpp(value.capsule);
    config.walk_speed = value.walk_speed;
    config.run_speed = value.run_speed;
    config.crouch_speed = value.crouch_speed;
    config.ground_acceleration = value.ground_acceleration;
    config.ground_deceleration = value.ground_deceleration;
    config.air_acceleration = value.air_acceleration;
    config.air_control = value.air_control;
    config.gravity = value.gravity;
    config.terminal_velocity = value.terminal_velocity;
    config.jump_speed = value.jump_speed;
    config.max_step_height = value.max_step_height;
    config.step_search_overshoot = value.step_search_overshoot;
    config.step_down_probe = value.step_down_probe;
    config.ground_snap_distance = value.ground_snap_distance;
    config.max_slope_degrees = value.max_slope_degrees;
    config.skin_width = value.skin_width;
    config.min_move_distance = value.min_move_distance;
    config.max_substep_distance = value.max_substep_distance;
    config.landing_state_duration = value.landing_state_duration;
    config.hit_react_duration = value.hit_react_duration;
    config.stair_visual_smoothing = value.stair_visual_smoothing;
    config.max_sweep_iterations = value.max_sweep_iterations;
    config.max_depenetration_iterations = value.max_depenetration_iterations;
    config.max_substeps = value.max_substeps;
    return config;
}

[[nodiscard]] MakotoMotorConfig to_c(const makoto::MotorConfig& value) noexcept {
    return {to_c(value.capsule),
            value.walk_speed,
            value.run_speed,
            value.crouch_speed,
            value.ground_acceleration,
            value.ground_deceleration,
            value.air_acceleration,
            value.air_control,
            value.gravity,
            value.terminal_velocity,
            value.jump_speed,
            value.max_step_height,
            value.step_search_overshoot,
            value.step_down_probe,
            value.ground_snap_distance,
            value.max_slope_degrees,
            value.skin_width,
            value.min_move_distance,
            value.max_substep_distance,
            value.landing_state_duration,
            value.hit_react_duration,
            value.stair_visual_smoothing,
            value.max_sweep_iterations,
            value.max_depenetration_iterations,
            value.max_substeps};
}

class CallbackWorld final : public makoto::CollisionWorld {
  public:
    explicit CallbackWorld(const MakotoWorldCallbacks& callbacks) : callbacks_(callbacks) {}

    [[nodiscard]] makoto::SweepHit sweep_capsule(const makoto::Capsule& capsule,
                                                 const makoto::Vec3& position,
                                                 const makoto::Vec3& direction,
                                                 float distance) const noexcept override {
        if (callbacks_.sweep_capsule == nullptr) {
            return {};
        }
        const MakotoSweepHit hit = callbacks_.sweep_capsule(
            callbacks_.user_data, to_c(capsule), to_c(position), to_c(direction), distance);
        return {hit.hit != 0U, hit.distance, to_cpp(hit.point), to_cpp(hit.normal),
                hit.collider_id};
    }

    [[nodiscard]] std::size_t
    overlap_capsule(const makoto::Capsule& capsule, const makoto::Vec3& position,
                    std::span<makoto::Penetration> results) const noexcept override {
        if (callbacks_.overlap_capsule == nullptr || results.empty()) {
            return 0U;
        }
        std::array<MakotoPenetration, 16> temporary{};
        const std::size_t capacity = std::min(results.size(), temporary.size());
        const std::size_t count = std::min<std::size_t>(
            callbacks_.overlap_capsule(callbacks_.user_data, to_c(capsule), to_c(position),
                                       temporary.data(), static_cast<uint32_t>(capacity)),
            capacity);
        for (std::size_t index = 0; index < count; ++index) {
            results[index] = {to_cpp(temporary[index].direction), temporary[index].depth,
                              temporary[index].collider_id};
        }
        return count;
    }

  private:
    MakotoWorldCallbacks callbacks_{};
};

void set_error(const char* message) noexcept { g_last_error = message; }

[[nodiscard]] bool finite(MakotoVec3 value) noexcept {
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}

} // namespace

extern "C" {

const char* MAKOTO_CALL makoto_version_string(void) { return "1.0.0"; }

uint32_t MAKOTO_CALL makoto_abi_version(void) { return MAKOTO_ABI_VERSION; }

const char* MAKOTO_CALL makoto_result_string(MakotoResult result) {
    switch (result) {
    case MAKOTO_OK:
        return "ok";
    case MAKOTO_ERROR_INVALID_ARGUMENT:
        return "invalid argument";
    case MAKOTO_ERROR_INVALID_CONFIG:
        return "invalid configuration";
    case MAKOTO_ERROR_OUT_OF_MEMORY:
        return "out of memory";
    case MAKOTO_ERROR_CALLBACK:
        return "collision callback failed";
    case MAKOTO_ERROR_INTERNAL:
        return "internal error";
    }
    return "unknown result";
}

const char* MAKOTO_CALL makoto_motion_state_name(MakotoMotionState state) {
    return makoto::motion_state_name(static_cast<makoto::MotionState>(state));
}

const char* MAKOTO_CALL makoto_last_error(void) { return g_last_error; }

MakotoMotorConfig MAKOTO_CALL makoto_motor_config_default(void) {
    return to_c(makoto::MotorConfig{});
}

MakotoResult MAKOTO_CALL makoto_motor_create(const MakotoMotorConfig* config,
                                             MakotoMotor** out_motor) {
    if (config == nullptr || out_motor == nullptr) {
        set_error("config and out_motor are required");
        return MAKOTO_ERROR_INVALID_ARGUMENT;
    }
    *out_motor = nullptr;
    const makoto::MotorConfig converted = to_cpp(*config);
    if (!converted.valid()) {
        set_error("motor configuration is invalid");
        return MAKOTO_ERROR_INVALID_CONFIG;
    }
    try {
        *out_motor = new MakotoMotor(converted);
        set_error("");
        return MAKOTO_OK;
    } catch (const std::bad_alloc&) {
        set_error("motor allocation failed");
        return MAKOTO_ERROR_OUT_OF_MEMORY;
    } catch (...) {
        set_error("unexpected motor creation failure");
        return MAKOTO_ERROR_INTERNAL;
    }
}

void MAKOTO_CALL makoto_motor_destroy(MakotoMotor* motor) { delete motor; }

MakotoResult MAKOTO_CALL makoto_motor_set_config(MakotoMotor* motor,
                                                 const MakotoMotorConfig* config) {
    if (motor == nullptr || config == nullptr) {
        set_error("motor and config are required");
        return MAKOTO_ERROR_INVALID_ARGUMENT;
    }
    if (!motor->implementation.set_config(to_cpp(*config))) {
        set_error("motor configuration is invalid");
        return MAKOTO_ERROR_INVALID_CONFIG;
    }
    set_error("");
    return MAKOTO_OK;
}

MakotoResult MAKOTO_CALL makoto_motor_teleport(MakotoMotor* motor, MakotoVec3 position,
                                               MakotoBool clear_velocity) {
    if (motor == nullptr || !finite(position)) {
        set_error("motor and a finite position are required");
        return MAKOTO_ERROR_INVALID_ARGUMENT;
    }
    motor->implementation.teleport(to_cpp(position), clear_velocity != 0U);
    set_error("");
    return MAKOTO_OK;
}

MakotoResult MAKOTO_CALL makoto_motor_set_velocity(MakotoMotor* motor, MakotoVec3 velocity) {
    if (motor == nullptr || !finite(velocity)) {
        set_error("motor and a finite velocity are required");
        return MAKOTO_ERROR_INVALID_ARGUMENT;
    }
    motor->implementation.set_velocity(to_cpp(velocity));
    set_error("");
    return MAKOTO_OK;
}

MakotoResult MAKOTO_CALL makoto_motor_add_impulse(MakotoMotor* motor, MakotoVec3 impulse) {
    if (motor == nullptr || !finite(impulse)) {
        set_error("motor and a finite impulse are required");
        return MAKOTO_ERROR_INVALID_ARGUMENT;
    }
    motor->implementation.add_impulse(to_cpp(impulse));
    set_error("");
    return MAKOTO_OK;
}

MakotoResult MAKOTO_CALL makoto_motor_receive_hit(MakotoMotor* motor, MakotoVec3 impulse,
                                                  float reaction_seconds) {
    if (motor == nullptr || !finite(impulse) || !std::isfinite(reaction_seconds)) {
        set_error("motor, finite impulse, and finite reaction time are required");
        return MAKOTO_ERROR_INVALID_ARGUMENT;
    }
    motor->implementation.receive_hit(to_cpp(impulse), reaction_seconds);
    set_error("");
    return MAKOTO_OK;
}

MakotoResult MAKOTO_CALL makoto_motor_update(MakotoMotor* motor,
                                             const MakotoWorldCallbacks* world,
                                             const MakotoMotorInput* input,
                                             float delta_seconds) {
    if (motor == nullptr || world == nullptr || input == nullptr ||
        world->sweep_capsule == nullptr || !finite(input->move) ||
        !std::isfinite(delta_seconds) || delta_seconds <= 0.0F) {
        set_error("valid motor, world, input, and positive delta time are required");
        return MAKOTO_ERROR_INVALID_ARGUMENT;
    }
    try {
        const CallbackWorld adapter(*world);
        const makoto::MotorInput converted{to_cpp(input->move), input->run != 0U,
                                           input->crouch != 0U,
                                           input->jump_pressed != 0U};
        motor->implementation.update(adapter, converted, delta_seconds);
        set_error("");
        return MAKOTO_OK;
    } catch (...) {
        set_error("collision callback crossed the C ABI with an exception");
        return MAKOTO_ERROR_CALLBACK;
    }
}

MakotoResult MAKOTO_CALL makoto_motor_get_snapshot(const MakotoMotor* motor,
                                                   MakotoMotorSnapshot* out_snapshot) {
    if (motor == nullptr || out_snapshot == nullptr) {
        set_error("motor and out_snapshot are required");
        return MAKOTO_ERROR_INVALID_ARGUMENT;
    }
    const makoto::MotorSnapshot& value = motor->implementation.snapshot();
    *out_snapshot = {to_c(value.position),
                     to_c(value.velocity),
                     to_c(value.ground_normal),
                     static_cast<MakotoMotionState>(value.state),
                     {value.animation.locomotion_speed,
                      value.animation.vertical_speed,
                      value.animation.grounded_weight,
                      value.animation.stair_weight,
                      value.animation.stair_direction,
                      value.animation.stride_phase,
                      value.animation.visual_height_offset},
                     value.events,
                     static_cast<MakotoBool>(value.grounded),
                     static_cast<MakotoBool>(value.on_stairs)};
    set_error("");
    return MAKOTO_OK;
}

} // extern "C"

