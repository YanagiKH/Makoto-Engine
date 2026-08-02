#include "makoto/makoto_engine.h"

#include <stdlib.h>
#include <string.h>

int main(void) {
    MakotoMotorConfig config = makoto_motor_config_default();
    MakotoMotor* motor = NULL;
    if (MAKOTO_ABI_VERSION != makoto_abi_version()) {
        return EXIT_FAILURE;
    }
    if (makoto_motor_create(&config, &motor) != MAKOTO_OK || motor == NULL) {
        return EXIT_FAILURE;
    }
    MakotoMotorSnapshot snapshot;
    memset(&snapshot, 0, sizeof(snapshot));
    const MakotoResult result = makoto_motor_get_snapshot(motor, &snapshot);
    makoto_motor_destroy(motor);
    return result == MAKOTO_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}

