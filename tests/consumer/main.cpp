#include "makoto/makoto.hpp"

#include <cstdlib>

int main() {
    const makoto::MotorConfig config{};
    return config.valid() && makoto::motion_state_name(makoto::MotionState::StairUp) != nullptr
               ? EXIT_SUCCESS
               : EXIT_FAILURE;
}

