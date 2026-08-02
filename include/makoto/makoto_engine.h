#ifndef MAKOTO_ENGINE_H
#define MAKOTO_ENGINE_H

#include "makoto/export.h"

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MAKOTO_VERSION_MAJOR 1
#define MAKOTO_VERSION_MINOR 0
#define MAKOTO_VERSION_PATCH 0
#define MAKOTO_ABI_VERSION 1

typedef uint8_t MakotoBool;

typedef enum MakotoResult {
    MAKOTO_OK = 0,
    MAKOTO_ERROR_INVALID_ARGUMENT = 1,
    MAKOTO_ERROR_INVALID_CONFIG = 2,
    MAKOTO_ERROR_OUT_OF_MEMORY = 3,
    MAKOTO_ERROR_CALLBACK = 4,
    MAKOTO_ERROR_INTERNAL = 5
} MakotoResult;

typedef enum MakotoMotionState {
    MAKOTO_STATE_IDLE = 0,
    MAKOTO_STATE_WALK = 1,
    MAKOTO_STATE_RUN = 2,
    MAKOTO_STATE_CROUCH = 3,
    MAKOTO_STATE_JUMP = 4,
    MAKOTO_STATE_FALL = 5,
    MAKOTO_STATE_LAND = 6,
    MAKOTO_STATE_HIT_REACT = 7,
    MAKOTO_STATE_STAIR_UP = 8,
    MAKOTO_STATE_STAIR_DOWN = 9
} MakotoMotionState;

typedef enum MakotoMotionEvent {
    MAKOTO_EVENT_NONE = 0,
    MAKOTO_EVENT_JUMPED = 1U << 0U,
    MAKOTO_EVENT_LANDED = 1U << 1U,
    MAKOTO_EVENT_STEPPED_UP = 1U << 2U,
    MAKOTO_EVENT_STEPPED_DOWN = 1U << 3U,
    MAKOTO_EVENT_HIT_STARTED = 1U << 4U,
    MAKOTO_EVENT_DEPENETRATED = 1U << 5U
} MakotoMotionEvent;

typedef struct MakotoVec3 {
    float x;
    float y;
    float z;
} MakotoVec3;

typedef struct MakotoCapsule {
    float radius;
    float height;
} MakotoCapsule;

typedef struct MakotoSweepHit {
    MakotoBool hit;
    float distance;
    MakotoVec3 point;
    MakotoVec3 normal;
    uint64_t collider_id;
} MakotoSweepHit;

typedef struct MakotoPenetration {
    MakotoVec3 direction;
    float depth;
    uint64_t collider_id;
} MakotoPenetration;

typedef struct MakotoMotorConfig {
    MakotoCapsule capsule;
    float walk_speed;
    float run_speed;
    float crouch_speed;
    float ground_acceleration;
    float ground_deceleration;
    float air_acceleration;
    float air_control;
    float gravity;
    float terminal_velocity;
    float jump_speed;
    float max_step_height;
    float step_search_overshoot;
    float step_down_probe;
    float ground_snap_distance;
    float max_slope_degrees;
    float skin_width;
    float min_move_distance;
    float max_substep_distance;
    float landing_state_duration;
    float hit_react_duration;
    float stair_visual_smoothing;
    uint32_t max_sweep_iterations;
    uint32_t max_depenetration_iterations;
    uint32_t max_substeps;
} MakotoMotorConfig;

typedef struct MakotoMotorInput {
    MakotoVec3 move;
    MakotoBool run;
    MakotoBool crouch;
    MakotoBool jump_pressed;
} MakotoMotorInput;

typedef struct MakotoAnimationFrame {
    float locomotion_speed;
    float vertical_speed;
    float grounded_weight;
    float stair_weight;
    float stair_direction;
    float stride_phase;
    float visual_height_offset;
} MakotoAnimationFrame;

typedef struct MakotoMotorSnapshot {
    MakotoVec3 position;
    MakotoVec3 velocity;
    MakotoVec3 ground_normal;
    MakotoMotionState state;
    MakotoAnimationFrame animation;
    uint32_t events;
    MakotoBool grounded;
    MakotoBool on_stairs;
} MakotoMotorSnapshot;

typedef MakotoSweepHit(MAKOTO_CALL* MakotoSweepCapsuleFn)(void* user_data,
                                                          MakotoCapsule capsule,
                                                          MakotoVec3 position,
                                                          MakotoVec3 direction,
                                                          float distance);

typedef uint32_t(MAKOTO_CALL* MakotoOverlapCapsuleFn)(void* user_data, MakotoCapsule capsule,
                                                      MakotoVec3 position,
                                                      MakotoPenetration* results,
                                                      uint32_t capacity);

typedef struct MakotoWorldCallbacks {
    void* user_data;
    MakotoSweepCapsuleFn sweep_capsule;
    MakotoOverlapCapsuleFn overlap_capsule;
} MakotoWorldCallbacks;

typedef struct MakotoMotor MakotoMotor;

MAKOTO_API const char* MAKOTO_CALL makoto_version_string(void);
MAKOTO_API uint32_t MAKOTO_CALL makoto_abi_version(void);
MAKOTO_API const char* MAKOTO_CALL makoto_result_string(MakotoResult result);
MAKOTO_API const char* MAKOTO_CALL makoto_motion_state_name(MakotoMotionState state);
MAKOTO_API const char* MAKOTO_CALL makoto_last_error(void);

MAKOTO_API MakotoMotorConfig MAKOTO_CALL makoto_motor_config_default(void);
MAKOTO_API MakotoResult MAKOTO_CALL makoto_motor_create(const MakotoMotorConfig* config,
                                                        MakotoMotor** out_motor);
MAKOTO_API void MAKOTO_CALL makoto_motor_destroy(MakotoMotor* motor);
MAKOTO_API MakotoResult MAKOTO_CALL makoto_motor_set_config(MakotoMotor* motor,
                                                            const MakotoMotorConfig* config);
MAKOTO_API MakotoResult MAKOTO_CALL makoto_motor_teleport(MakotoMotor* motor,
                                                          MakotoVec3 position,
                                                          MakotoBool clear_velocity);
MAKOTO_API MakotoResult MAKOTO_CALL makoto_motor_set_velocity(MakotoMotor* motor,
                                                              MakotoVec3 velocity);
MAKOTO_API MakotoResult MAKOTO_CALL makoto_motor_add_impulse(MakotoMotor* motor,
                                                             MakotoVec3 impulse);
MAKOTO_API MakotoResult MAKOTO_CALL makoto_motor_receive_hit(MakotoMotor* motor,
                                                             MakotoVec3 impulse,
                                                             float reaction_seconds);
MAKOTO_API MakotoResult MAKOTO_CALL makoto_motor_update(MakotoMotor* motor,
                                                        const MakotoWorldCallbacks* world,
                                                        const MakotoMotorInput* input,
                                                        float delta_seconds);
MAKOTO_API MakotoResult MAKOTO_CALL makoto_motor_get_snapshot(const MakotoMotor* motor,
                                                              MakotoMotorSnapshot* out_snapshot);

#ifdef __cplusplus
}
#endif

#endif

