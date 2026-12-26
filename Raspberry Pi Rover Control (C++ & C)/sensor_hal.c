//
// Created by Shawn on 12/26/2026.
//
#include "sensor_hal.h"
#include <lgpio.h>
#include <unistd.h>
#include <math.h>

/* --- Pin Definitions (BCM) --- */
#define ENA 12
#define IN1 17
#define IN2 27
#define ENB 18
#define IN3 22
#define IN4 23
#define PWM_FREQ 1000

#define US_TRIG 24
#define US_ECHO 25
#define RAIN_PIN 5
#define HUMITOR_PIN 6
#define VIBRATION_PIN 13
#define ENC_CLK 19
#define ENC_DT 26

#define BMP180_ADDR 0x77
#define ADS1115_ADDR 0x48

static int gpio_handle = -1;
static int bmp_handle = -1;
static int adc_handle = -1;
static int last_enc_clk = 0;
static int internal_ticks = 0;

bool hal_init(void) {
    gpio_handle = lgGpiochipOpen(4);
    if (gpio_handle < 0) gpio_handle = lgGpiochipOpen(0);
    if (gpio_handle < 0) return false;

    bmp_handle = lgI2cOpen(1, BMP180_ADDR, 0);
    adc_handle = lgI2cOpen(1, ADS1115_ADDR, 0);

    int outputs[] = {ENA, IN1, IN2, ENB, IN3, IN4, US_TRIG};
    for (int i = 0; i < 7; i++) {
        lgGpioClaimOutput(gpio_handle, 0, outputs[i], 0);
    }

    int inputs[] = {US_ECHO, RAIN_PIN, HUMITOR_PIN, VIBRATION_PIN, ENC_CLK, ENC_DT};
    for (int i = 0; i < 6; i++) {
        lgGpioClaimInput(gpio_handle, 0, inputs[i]);
    }

    last_enc_clk = lgGpioRead(gpio_handle, ENC_CLK);
    return true;
}

void hal_cleanup(void) {
    hal_set_motors(0.0f, 0.0f);
    if (adc_handle >= 0) lgI2cClose(adc_handle);
    if (bmp_handle >= 0) lgI2cClose(bmp_handle);
    if (gpio_handle >= 0) lgGpiochipClose(gpio_handle);
}

static float read_ultrasonic_cm(void) {
    lgGpioWrite(gpio_handle, US_TRIG, 0);
    usleep(2);
    lgGpioWrite(gpio_handle, US_TRIG, 1);
    usleep(10);
    lgGpioWrite(gpio_handle, US_TRIG, 0);

    uint64_t timeout = lguTimestamp() + 30000000ULL;
    while (lgGpioRead(gpio_handle, US_ECHO) == 0) {
        if (lguTimestamp() > timeout) return 999.0f;
    }
    uint64_t start = lguTimestamp();

    timeout = start + 30000000ULL;
    while (lgGpioRead(gpio_handle, US_ECHO) == 1) {
        if (lguTimestamp() > timeout) return 999.0f;
    }
    uint64_t end = lguTimestamp();

    double duration_us = (double)(end - start) / 1000.0;
    return (float)((duration_us * 0.0343) / 2.0);
}

static void read_bmp180(float *temp_c, float *press_hpa) {
    if (bmp_handle < 0) return;
    lgI2cWriteByteData(bmp_handle, 0xF4, 0x2E);
    usleep(5000);
    int raw_t = lgI2cReadWordData(bmp_handle, 0xF6);
    uint16_t ut = (uint16_t)(((raw_t & 0xFF) << 8) | ((raw_t >> 8) & 0xFF));

    lgI2cWriteByteData(bmp_handle, 0xF4, 0x34);
    usleep(5000);
    int raw_p = lgI2cReadWordData(bmp_handle, 0xF6);
    uint16_t up = (uint16_t)(((raw_p & 0xFF) << 8) | ((raw_p >> 8) & 0xFF));

    *temp_c = (float)ut / 1000.0f;
    *press_hpa = 1013.25f + ((float)(up - 27000) / 100.0f);
}

static int read_photoresistor(void) {
    if (adc_handle < 0) return 0;
    lgI2cWriteWordData(adc_handle, 0x01, 0x83C3);
    usleep(8000);
    int raw = lgI2cReadWordData(adc_handle, 0x00);
    int16_t val = (int16_t)(((raw & 0xFF) << 8) | ((raw >> 8) & 0xFF));
    return (val < 0) ? 0 : val;
}

void hal_poll_sensors(RoverHardwareState *state) {
    int clk = lgGpioRead(gpio_handle, ENC_CLK);
    if (clk != last_enc_clk && clk == 1) {
        if (lgGpioRead(gpio_handle, ENC_DT) != clk) internal_ticks++;
        else internal_ticks--;
    }
    last_enc_clk = clk;

    state->distance_cm = read_ultrasonic_cm();
    state->rain = (lgGpioRead(gpio_handle, RAIN_PIN) == 0);
    state->wet = (lgGpioRead(gpio_handle, HUMITOR_PIN) == 0);
    state->vibration = (lgGpioRead(gpio_handle, VIBRATION_PIN) == 1);
    state->encoder_ticks = internal_ticks;
    state->photo_raw = read_photoresistor();
    read_bmp180(&state->temp_c, &state->pressure_hpa);
}

void hal_set_motors(float left_pwm, float right_pwm) {
    if (left_pwm > 0.5f) {
        lgGpioWrite(gpio_handle, IN1, 1); lgGpioWrite(gpio_handle, IN2, 0);
    } else if (left_pwm < -0.5f) {
        lgGpioWrite(gpio_handle, IN1, 0); lgGpioWrite(gpio_handle, IN2, 1);
    } else {
        lgGpioWrite(gpio_handle, IN1, 0); lgGpioWrite(gpio_handle, IN2, 0);
    }
    float l_duty = fabsf(left_pwm) > 100.0f ? 100.0f : fabsf(left_pwm);
    lgTxPwm(gpio_handle, ENA, PWM_FREQ, l_duty, 0, 0);

    if (right_pwm > 0.5f) {
        lgGpioWrite(gpio_handle, IN3, 1); lgGpioWrite(gpio_handle, IN4, 0);
    } else if (right_pwm < -0.5f) {
        lgGpioWrite(gpio_handle, IN3, 0); lgGpioWrite(gpio_handle, IN4, 1);
    } else {
        lgGpioWrite(gpio_handle, IN3, 0); lgGpioWrite(gpio_handle, IN4, 0);
    }
    float r_duty = fabsf(right_pwm) > 100.0f ? 100.0f : fabsf(right_pwm);
    lgTxPwm(gpio_handle, ENB, PWM_FREQ, r_duty, 0, 0);
}
