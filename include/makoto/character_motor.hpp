#pragma once

#include "makoto/collision.hpp"
#include "makoto/export.h"

#include <cstdint>

namespace makoto {

enum class MotionState : std::uint8_t {
    Idle = 0,
    Walk = 1,
    Run = 2,
    Crouch = 3,
    Jump = 4,
    Fall = 5,
    Land = 6,
    HitReact = 7,
    StairUp = 8,
    StairDown = 9,
};

enum MotionEvent : std::uint32_t {
    MotionEventNone = 0,
    MotionEventJumped = 1U << 0U,
    MotionEventLanded = 1U << 1U,
    MotionEventSteppedUp = 1U << 2U,
    MotionEventSteppedDown = 1U << 3U,
    MotionEventHitStarted = 1U << 4U,
    MotionEventDepenetrated = 1U << 5U,
};

struct MotorConfig {
    Capsule capsule{};
    float walk_speed{2.4F};
    float run_speed{5.8F};
    float crouch_speed{1.5F};
    float ground_acceleration{28.0F};
    float ground_deceleration{36.0F};
    float air_acceleration{8.0F};
    float air_control{0.45F};
    float gravity{24.0F};
    float terminal_velocity{45.0F};
    float jump_speed{7.0F};
    float max_step_height{0.38F};
    float step_search_overshoot{0.04F};
    float step_down_probe{0.48F};
    float ground_snap_distance{0.16F};
    float max_slope_degrees{48.0F};
    float skin_width{0.02F};
    float min_move_distance{0.0001F};
    float max_substep_distance{0.20F};
    float landing_state_duration{0.12F};
    float hit_react_duration{0.22F};
    float stair_visual_smoothing{18.0F};
    std::uint32_t max_sweep_iterations{6};
    std::uint32_t max_depenetration_iterations{4};
    std::uint32_t max_substeps{8};

    [[nodiscard]] MAKOTO_API bool valid() const noexcept;
};

struct MotorInput {
    Vec3 move{};
    bool run{false};
    bool crouch{false};
    bool jump_pressed{false};
};

struct AnimationFrame {
    float locomotion_speed{0.0F};
    float vertical_speed{0.0F};
    float grounded_weight{0.0F};
    float stair_weight{0.0F};
    float stair_direction{0.0F};
    float stride_phase{0.0F};
    float visual_height_offset{0.0F};
};

struct MotorSnapshot {
    Vec3 position{};
    Vec3 velocity{};
    Vec3 ground_normal{kUp};
    MotionState state{MotionState::Idle};
    AnimationFrame animation{};
    std::uint32_t events{MotionEventNone};
    bool grounded{false};
    bool on_stairs{false};
};

class MAKOTO_API CharacterMotor {
  public:
    explicit CharacterMotor(MotorConfig config = {}) noexcept;

    [[nodiscard]] const MotorConfig& config() const noexcept { return config_; }
    [[nodiscard]] const MotorSnapshot& snapshot() const noexcept { return snapshot_; }

    bool set_config(const MotorConfig& config) noexcept;
    void teleport(const Vec3& position, bool clear_velocity = true) noexcept;
    void set_velocity(const Vec3& velocity) noexcept;
    void add_impulse(const Vec3& impulse) noexcept;
    void receive_hit(const Vec3& impulse, float reaction_seconds = -1.0F) noexcept;
    void update(const CollisionWorld& world, const MotorInput& input, float delta_seconds) noexcept;

  private:
    struct StepResult {
        bool accepted{false};
        Vec3 position{};
        float height{0.0F};
    };

    [[nodiscard]] bool walkable(const Vec3& normal) const noexcept;
    [[nodiscard]] StepResult try_step(const CollisionWorld& world, const Vec3& position,
                                      const Vec3& horizontal_move) const noexcept;
    [[nodiscard]] Vec3 sweep_and_slide(const CollisionWorld& world, const Vec3& start,
                                       const Vec3& displacement) noexcept;
    [[nodiscard]] Vec3 depenetrate(const CollisionWorld& world, const Vec3& position) noexcept;
    void probe_ground(const CollisionWorld& world, bool allow_snap) noexcept;
    void update_state(const MotorInput& input, float horizontal_speed, float delta_seconds,
                      bool was_grounded) noexcept;
    void update_animation(float horizontal_speed, float delta_seconds) noexcept;

    MotorConfig config_{};
    MotorSnapshot snapshot_{};
    float state_timer_{0.0F};
    float hit_timer_{0.0F};
    float stair_sign_{0.0F};
    std::uint32_t pending_events_{MotionEventNone};
};

[[nodiscard]] MAKOTO_API const char* motion_state_name(MotionState state) noexcept;

} // namespace makoto
