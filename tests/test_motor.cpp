#include "makoto/makoto.hpp"
#include "makoto/makoto_engine.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <span>
#include <string_view>

namespace {

int g_failures = 0;

void check(bool condition, std::string_view expression, std::string_view test, int line) {
    if (!condition) {
        ++g_failures;
        std::cerr << "FAIL " << test << ':' << line << " -> " << expression << '\n';
    }
}

#define CHECK(test_name, expression) check((expression), #expression, (test_name), __LINE__)

class PlaneWorld : public makoto::CollisionWorld {
  public:
    explicit PlaneWorld(float wall_x = 0.0F) : wall_x_(wall_x) {}

    [[nodiscard]] makoto::SweepHit sweep_capsule(const makoto::Capsule& capsule,
                                                 const makoto::Vec3& position,
                                                 const makoto::Vec3& direction,
                                                 float distance) const noexcept override {
        makoto::SweepHit closest{};
        closest.distance = distance + 1.0F;

        if (direction.y < -0.00001F) {
            const float gap = position.y - capsule.height * 0.5F;
            const float floor_distance = gap / -direction.y;
            if (floor_distance >= 0.0F && floor_distance <= distance) {
                closest = {true,
                           floor_distance,
                           {position.x + direction.x * floor_distance, 0.0F,
                            position.z + direction.z * floor_distance},
                           makoto::kUp,
                           1U};
            }
        }

        if (wall_x_ > 0.0F && direction.x > 0.00001F) {
            const float gap = wall_x_ - capsule.radius - position.x;
            const float wall_distance = gap / direction.x;
            if (wall_distance >= 0.0F && wall_distance <= distance &&
                (!closest.hit || wall_distance < closest.distance)) {
                closest = {true,
                           wall_distance,
                           {wall_x_, position.y + direction.y * wall_distance, position.z},
                           {-1.0F, 0.0F, 0.0F},
                           2U};
            }
        }

        return closest.hit ? closest : makoto::SweepHit{};
    }

    [[nodiscard]] std::size_t
    overlap_capsule(const makoto::Capsule& capsule, const makoto::Vec3& position,
                    std::span<makoto::Penetration> results) const noexcept override {
        std::size_t count = 0U;
        const float floor_depth = capsule.height * 0.5F - position.y;
        if (floor_depth > 0.0F && count < results.size()) {
            results[count++] = {makoto::kUp, floor_depth, 1U};
        }
        if (wall_x_ > 0.0F) {
            const float wall_depth = position.x + capsule.radius - wall_x_;
            if (wall_depth > 0.0F && count < results.size()) {
                results[count++] = {{-1.0F, 0.0F, 0.0F}, wall_depth, 2U};
            }
        }
        return count;
    }

  private:
    float wall_x_{0.0F};
};

class StairWorld final : public makoto::CollisionWorld {
  public:
    explicit StairWorld(float step_height = 0.20F, bool low_ceiling = false)
        : step_height_(step_height), low_ceiling_(low_ceiling) {}

    [[nodiscard]] float surface(float x) const noexcept {
        return x >= 1.0F ? step_height_ : 0.0F;
    }

    [[nodiscard]] makoto::SweepHit sweep_capsule(const makoto::Capsule& capsule,
                                                 const makoto::Vec3& position,
                                                 const makoto::Vec3& direction,
                                                 float distance) const noexcept override {
        if (direction.y > 0.90F && low_ceiling_ && distance > 0.10F) {
            return {true,
                    0.10F,
                    {position.x, position.y + 0.10F, position.z},
                    makoto::kDown,
                    4U};
        }
        if (direction.y < -0.90F) {
            const float height = surface(position.x);
            const float gap = position.y - capsule.height * 0.5F - height;
            const float hit_distance = std::max(0.0F, gap / -direction.y);
            if (hit_distance <= distance) {
                return {true,
                        hit_distance,
                        {position.x, height, position.z},
                        makoto::kUp,
                        position.x >= 1.0F ? 2U : 1U};
            }
            return {};
        }

        if (direction.x > 0.0001F) {
            const float bottom = position.y - capsule.height * 0.5F;
            const float collision_x = 1.0F - capsule.radius;
            const float hit_distance = (collision_x - position.x) / direction.x;
            if (bottom < step_height_ && hit_distance >= 0.0F && hit_distance <= distance) {
                return {true,
                        hit_distance,
                        {1.0F, position.y, position.z},
                        {-1.0F, 0.0F, 0.0F},
                        3U};
            }
        }
        return {};
    }

    [[nodiscard]] std::size_t
    overlap_capsule(const makoto::Capsule&, const makoto::Vec3&,
                    std::span<makoto::Penetration>) const noexcept override {
        return 0U;
    }

  private:
    float step_height_{0.20F};
    bool low_ceiling_{false};
};

makoto::MotorConfig fast_config() {
    makoto::MotorConfig config{};
    config.walk_speed = 4.0F;
    config.run_speed = 4.0F;
    config.ground_acceleration = 100.0F;
    config.ground_deceleration = 100.0F;
    config.max_substep_distance = 10.0F;
    config.max_substeps = 1U;
    config.landing_state_duration = 0.0F;
    return config;
}

void ground_motor(makoto::CharacterMotor& motor, const makoto::CollisionWorld& world,
                  const makoto::Vec3& position = {0.0F, 0.90F, 0.0F}) {
    motor.teleport(position);
    motor.update(world, {}, 1.0F / 60.0F);
}

void test_configuration() {
    constexpr std::string_view name = "configuration";
    makoto::MotorConfig config{};
    CHECK(name, config.valid());
    config.capsule.radius = -1.0F;
    CHECK(name, !config.valid());
    config = {};
    config.max_slope_degrees = 90.0F;
    CHECK(name, !config.valid());
}

void test_ground_and_walk() {
    constexpr std::string_view name = "ground_and_walk";
    PlaneWorld world;
    makoto::CharacterMotor motor(fast_config());
    ground_motor(motor, world);
    CHECK(name, motor.snapshot().grounded);

    makoto::MotorInput input{};
    input.move = {1.0F, 0.0F, 0.0F};
    motor.update(world, input, 0.10F);
    CHECK(name, motor.snapshot().position.x > 0.30F);
    CHECK(name, motor.snapshot().state == makoto::MotionState::Walk);
    CHECK(name, motor.snapshot().animation.locomotion_speed > 0.90F);
}

void test_wall_collision() {
    constexpr std::string_view name = "wall_collision";
    PlaneWorld world(1.0F);
    makoto::CharacterMotor motor(fast_config());
    ground_motor(motor, world);
    makoto::MotorInput input{};
    input.move = {1.0F, 0.0F, 0.0F};
    motor.update(world, input, 0.25F);
    CHECK(name, motor.snapshot().position.x <= 0.64F);
    CHECK(name, motor.snapshot().velocity.x <= 0.001F);
}

void test_jump_and_land() {
    constexpr std::string_view name = "jump_and_land";
    PlaneWorld world;
    makoto::CharacterMotor motor;
    ground_motor(motor, world);
    makoto::MotorInput input{};
    input.jump_pressed = true;
    motor.update(world, input, 1.0F / 60.0F);
    CHECK(name, !motor.snapshot().grounded);
    CHECK(name, motor.snapshot().state == makoto::MotionState::Jump);
    CHECK(name, (motor.snapshot().events & makoto::MotionEventJumped) != 0U);

    bool landed = false;
    for (int frame = 0; frame < 240; ++frame) {
        motor.update(world, {}, 1.0F / 60.0F);
        if ((motor.snapshot().events & makoto::MotionEventLanded) != 0U) {
            landed = true;
            break;
        }
    }
    CHECK(name, landed);
    CHECK(name, motor.snapshot().grounded);
    CHECK(name, motor.snapshot().position.y >= 0.899F);
}

void test_step_up() {
    constexpr std::string_view name = "step_up";
    StairWorld world;
    makoto::CharacterMotor motor(fast_config());
    ground_motor(motor, world);
    makoto::MotorInput input{};
    input.move = {1.0F, 0.0F, 0.0F};
    motor.update(world, input, 0.25F);
    CHECK(name, motor.snapshot().position.x > 0.95F);
    CHECK(name, motor.snapshot().position.y > 1.09F);
    CHECK(name, motor.snapshot().grounded);
    CHECK(name, motor.snapshot().on_stairs);
    CHECK(name, motor.snapshot().state == makoto::MotionState::StairUp);
    CHECK(name, (motor.snapshot().events & makoto::MotionEventSteppedUp) != 0U);
    CHECK(name, motor.snapshot().animation.visual_height_offset < 0.0F);
}

void test_step_down() {
    constexpr std::string_view name = "step_down";
    StairWorld world;
    makoto::CharacterMotor motor(fast_config());
    ground_motor(motor, world, {1.20F, 1.10F, 0.0F});
    makoto::MotorInput input{};
    input.move = {-1.0F, 0.0F, 0.0F};
    motor.update(world, input, 0.25F);
    CHECK(name, motor.snapshot().position.x < 0.30F);
    CHECK(name, motor.snapshot().position.y < 0.95F);
    CHECK(name, motor.snapshot().grounded);
    CHECK(name, motor.snapshot().on_stairs);
    CHECK(name, motor.snapshot().state == makoto::MotionState::StairDown);
    CHECK(name, (motor.snapshot().events & makoto::MotionEventSteppedDown) != 0U);
}

void test_step_rejection() {
    constexpr std::string_view name = "step_rejection";
    makoto::MotorInput input{};
    input.move = {1.0F, 0.0F, 0.0F};

    StairWorld tall_step(0.55F);
    makoto::CharacterMotor tall_motor(fast_config());
    ground_motor(tall_motor, tall_step);
    tall_motor.update(tall_step, input, 0.25F);
    CHECK(name, tall_motor.snapshot().position.x < 0.70F);
    CHECK(name, !tall_motor.snapshot().on_stairs);
    CHECK(name, (tall_motor.snapshot().events & makoto::MotionEventSteppedUp) == 0U);

    StairWorld low_ceiling(0.20F, true);
    makoto::CharacterMotor ceiling_motor(fast_config());
    ground_motor(ceiling_motor, low_ceiling);
    ceiling_motor.update(low_ceiling, input, 0.25F);
    CHECK(name, ceiling_motor.snapshot().position.x < 0.70F);
    CHECK(name, !ceiling_motor.snapshot().on_stairs);
}

void test_analog_input() {
    constexpr std::string_view name = "analog_input";
    PlaneWorld world;
    makoto::CharacterMotor motor(fast_config());
    ground_motor(motor, world);
    makoto::MotorInput input{};
    input.move = {0.50F, 0.0F, 0.0F};
    motor.update(world, input, 0.10F);
    CHECK(name, motor.snapshot().velocity.x > 1.99F);
    CHECK(name, motor.snapshot().velocity.x < 2.01F);
    CHECK(name, motor.snapshot().animation.locomotion_speed > 0.49F);
    CHECK(name, motor.snapshot().animation.locomotion_speed < 0.51F);
}

void test_depenetration() {
    constexpr std::string_view name = "depenetration";
    PlaneWorld world;
    makoto::CharacterMotor motor;
    motor.teleport({0.0F, 0.50F, 0.0F});
    motor.update(world, {}, 1.0F / 60.0F);
    CHECK(name, motor.snapshot().position.y >= 0.90F);
    CHECK(name, (motor.snapshot().events & makoto::MotionEventDepenetrated) != 0U);
}

void test_hit_reaction() {
    constexpr std::string_view name = "hit_reaction";
    PlaneWorld world;
    makoto::CharacterMotor motor;
    ground_motor(motor, world);
    motor.receive_hit({-2.0F, 1.0F, 0.0F}, 0.20F);
    motor.update(world, {}, 1.0F / 60.0F);
    CHECK(name, motor.snapshot().state == makoto::MotionState::HitReact);
    CHECK(name, (motor.snapshot().events & makoto::MotionEventHitStarted) != 0U);
    CHECK(name, motor.snapshot().velocity.x < 0.0F);
}

MakotoSweepHit MAKOTO_CALL c_floor_sweep(void*, MakotoCapsule capsule, MakotoVec3 position,
                                         MakotoVec3 direction, float distance) {
    MakotoSweepHit result{};
    if (direction.y >= 0.0F) {
        return result;
    }
    const float hit_distance = (position.y - capsule.height * 0.5F) / -direction.y;
    if (hit_distance >= 0.0F && hit_distance <= distance) {
        result.hit = 1U;
        result.distance = hit_distance;
        result.normal = {0.0F, 1.0F, 0.0F};
    }
    return result;
}

uint32_t MAKOTO_CALL c_floor_overlap(void*, MakotoCapsule capsule, MakotoVec3 position,
                                    MakotoPenetration* results, uint32_t capacity) {
    const float depth = capsule.height * 0.5F - position.y;
    if (depth <= 0.0F || results == nullptr || capacity == 0U) {
        return 0U;
    }
    results[0] = {{0.0F, 1.0F, 0.0F}, depth, 1U};
    return 1U;
}

void test_c_api() {
    constexpr std::string_view name = "c_api";
    MakotoMotorConfig config = makoto_motor_config_default();
    MakotoMotor* motor = nullptr;
    CHECK(name, makoto_motor_create(&config, &motor) == MAKOTO_OK);
    CHECK(name, motor != nullptr);
    CHECK(name, makoto_motor_teleport(motor, {0.0F, 0.90F, 0.0F}, 1U) == MAKOTO_OK);
    const MakotoWorldCallbacks world{nullptr, c_floor_sweep, c_floor_overlap};
    const MakotoMotorInput input{{1.0F, 0.0F, 0.0F}, 0U, 0U, 0U};
    CHECK(name, makoto_motor_update(motor, &world, &input, 1.0F / 60.0F) == MAKOTO_OK);
    MakotoMotorSnapshot snapshot{};
    CHECK(name, makoto_motor_get_snapshot(motor, &snapshot) == MAKOTO_OK);
    CHECK(name, snapshot.grounded != 0U);
    CHECK(name, std::string_view(makoto_version_string()) == "1.0.0");
    CHECK(name, makoto_abi_version() == MAKOTO_ABI_VERSION);
    CHECK(name, makoto_motor_update(nullptr, &world, &input, 1.0F / 60.0F) ==
                    MAKOTO_ERROR_INVALID_ARGUMENT);
    CHECK(name, std::string_view(makoto_last_error()).find("required") !=
                    std::string_view::npos);
    makoto_motor_destroy(motor);

    config.capsule.radius = -1.0F;
    CHECK(name, makoto_motor_create(&config, &motor) == MAKOTO_ERROR_INVALID_CONFIG);
}

} // namespace

int main() {
    test_configuration();
    test_ground_and_walk();
    test_wall_collision();
    test_jump_and_land();
    test_step_up();
    test_step_down();
    test_step_rejection();
    test_analog_input();
    test_depenetration();
    test_hit_reaction();
    test_c_api();

    if (g_failures != 0) {
        std::cerr << g_failures << " assertion(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All Makoto Engine tests passed\n";
    return EXIT_SUCCESS;
}
