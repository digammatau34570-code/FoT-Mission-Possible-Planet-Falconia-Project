#ifndef SENSOR_HAL_H
#define SENSOR_HAL_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float distance_cm;
    float temp_c;
    float pressure_hpa;
    bool rain;
    bool wet;
    bool vibration;
    int encoder_ticks;
    int photo_raw;
} RoverHardwareState;

bool hal_init(void);
void hal_cleanup(void);
void hal_poll_sensors(RoverHardwareState *state);
void hal_set_motors(float left_pwm, float right_pwm);

#ifdef __cplusplus
}
#endif

#endif // SENSOR_HAL_H
