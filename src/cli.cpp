#include "makoto/makoto.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <span>
#include <string_view>

namespace {

class FlatWorld final : public makoto::CollisionWorld {
  public:
    [[nodiscard]] makoto::SweepHit sweep_capsule(const makoto::Capsule& capsule,
                                                 const makoto::Vec3& position,
                                                 const makoto::Vec3& direction,
                                                 float distance) const noexcept override {
        if (direction.y >= -0.0001F) {
            return {};
        }
        const float gap = position.y - capsule.height * 0.5F;
        const float hit_distance = gap / -direction.y;
        if (hit_distance < 0.0F || hit_distance > distance) {
            return {};
        }
        return {true, hit_distance, {position.x, 0.0F, position.z}, makoto::kUp, 1U};
    }

    [[nodiscard]] std::size_t
    overlap_capsule(const makoto::Capsule& capsule, const makoto::Vec3& position,
                    std::span<makoto::Penetration> results) const noexcept override {
        const float depth = capsule.height * 0.5F - position.y;
        if (depth <= 0.0F || results.empty()) {
            return 0U;
        }
        results[0] = {makoto::kUp, depth, 1U};
        return 1U;
    }
};

int doctor() {
    const makoto::MotorConfig config{};
    std::cout << "Makoto Engine 1.0.0\n"
              << "ABI: 1\n"
              << "Configuration: " << (config.valid() ? "valid" : "invalid") << '\n'
              << "Capsule: radius=" << config.capsule.radius
              << " height=" << config.capsule.height << '\n'
              << "Motion states: idle walk run crouch jump fall land hit_react stair_up "
                 "stair_down\n"
              << "Status: ready\n";
    return config.valid() ? EXIT_SUCCESS : EXIT_FAILURE;
}

int simulate() {
    FlatWorld world;
    makoto::CharacterMotor motor;
    motor.teleport({0.0F, 0.90F, 0.0F});
    constexpr float delta = 1.0F / 60.0F;

    std::cout << "frame,x,y,z,vx,vy,vz,state,grounded,events\n";
    for (int frame = 0; frame < 240; ++frame) {
        makoto::MotorInput input{};
        input.move = frame < 180 ? makoto::Vec3{1.0F, 0.0F, 0.0F} : makoto::Vec3{};
        input.run = frame >= 60 && frame < 180;
        input.jump_pressed = frame == 100;
        motor.update(world, input, delta);
        const auto& state = motor.snapshot();
        if (frame % 10 == 0 || state.events != makoto::MotionEventNone) {
            std::cout << frame << ',' << std::fixed << std::setprecision(3) << state.position.x
                      << ',' << state.position.y << ',' << state.position.z << ','
                      << state.velocity.x << ',' << state.velocity.y << ',' << state.velocity.z
                      << ',' << makoto::motion_state_name(state.state) << ','
                      << static_cast<int>(state.grounded) << ',' << state.events << '\n';
        }
    }
    return EXIT_SUCCESS;
}

void usage(const char* executable) {
    std::cout << "Usage: " << executable << " <doctor|simulate|version>\n";
}

} // namespace

int main(int argc, char** argv) {
    const std::string_view command = argc > 1 ? argv[1] : "doctor";
    if (command == "doctor") {
        return doctor();
    }
    if (command == "simulate") {
        return simulate();
    }
    if (command == "version" || command == "--version") {
        std::cout << "Makoto Engine 1.0.0\n";
        return EXIT_SUCCESS;
    }
    usage(argv[0]);
    return EXIT_FAILURE;
}

