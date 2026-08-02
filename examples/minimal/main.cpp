#include "makoto/makoto.hpp"

#include <iostream>
#include <span>

class GamePhysics final : public makoto::CollisionWorld {
  public:
    makoto::SweepHit sweep_capsule(const makoto::Capsule& capsule,
                                   const makoto::Vec3& position,
                                   const makoto::Vec3& direction,
                                   float distance) const noexcept override {
        // Replace this body with the capsule sweep from the host engine.
        if (direction.y < 0.0F) {
            const float gap = position.y - capsule.height * 0.5F;
            const float hit_distance = gap / -direction.y;
            if (hit_distance >= 0.0F && hit_distance <= distance) {
                return {true, hit_distance, {position.x, 0.0F, position.z}, makoto::kUp, 1U};
            }
        }
        return {};
    }

    std::size_t overlap_capsule(const makoto::Capsule&, const makoto::Vec3&,
                                std::span<makoto::Penetration>) const noexcept override {
        // Return minimum-translation vectors from the host engine here.
        return 0U;
    }
};

int main() {
    GamePhysics physics;
    makoto::CharacterMotor character;
    character.teleport({0.0F, 0.90F, 0.0F});

    makoto::MotorInput input{};
    input.move = {0.0F, 0.0F, 1.0F};
    input.run = true;
    character.update(physics, input, 1.0F / 60.0F);

    const makoto::MotorSnapshot& frame = character.snapshot();
    std::cout << "state=" << makoto::motion_state_name(frame.state)
              << " position=" << frame.position.x << ',' << frame.position.y << ','
              << frame.position.z << '\n';
}

