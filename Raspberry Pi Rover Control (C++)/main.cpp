#include <lgpio.h>
#include <iostream>
#include <thread>
#include <chrono>

// Motor Driver Pins (BCM Numbering)
const int ENA = 12; // Left PWM
const int IN1 = 17;
const int IN2 = 27;

const int ENB = 18; // Right PWM
const int IN3 = 22;
const int IN4 = 23;

// 5 Sensor Pins (Left to Right, BCM Numbering)
const int SENSORS[5] = {5, 6, 13, 19, 26};

// Motor speed percentage (0.0 to 100.0)
const float MOTOR_SPEED = 65.0f;
const int PWM_FREQ = 1000; // 1 kHz

int chipHandle;

void sleepMs(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

void setSpeed(float leftPct, float rightPct) {
    lgTxPwm(chipHandle, ENA, PWM_FREQ, leftPct, 0, 0);
    lgTxPwm(chipHandle, ENB, PWM_FREQ, rightPct, 0, 0);
}

void moveForward() {
    setSpeed(MOTOR_SPEED, MOTOR_SPEED);
    lgGpioWrite(chipHandle, IN1, 1);
    lgGpioWrite(chipHandle, IN2, 0);
    lgGpioWrite(chipHandle, IN3, 1);
    lgGpioWrite(chipHandle, IN4, 0);
}

void moveBackward() {
    setSpeed(MOTOR_SPEED, MOTOR_SPEED);
    lgGpioWrite(chipHandle, IN1, 0);
    lgGpioWrite(chipHandle, IN2, 1);
    lgGpioWrite(chipHandle, IN3, 0);
    lgGpioWrite(chipHandle, IN4, 1);
}

void turnLeft() {
    setSpeed(MOTOR_SPEED, MOTOR_SPEED);
    lgGpioWrite(chipHandle, IN1, 0);
    lgGpioWrite(chipHandle, IN2, 1);
    lgGpioWrite(chipHandle, IN3, 1);
    lgGpioWrite(chipHandle, IN4, 0);
}

void turnRight() {
    setSpeed(MOTOR_SPEED, MOTOR_SPEED);
    lgGpioWrite(chipHandle, IN1, 1);
    lgGpioWrite(chipHandle, IN2, 0);
    lgGpioWrite(chipHandle, IN3, 0);
    lgGpioWrite(chipHandle, IN4, 1);
}

void stopRover() {
    setSpeed(0.0f, 0.0f);
}

int main() {
    // Open GPIO chip (gpiochip4 on Pi 5, gpiochip0 on Pi 3/4)
    chipHandle = lgGpiochipOpen(4);
    if (chipHandle < 0) {
        chipHandle = lgGpiochipOpen(0);
    }
    if (chipHandle < 0) {
        std::cerr << "Failed to open GPIO chip!" << std::endl;
        return 1;
    }

    // Claim motor pins as outputs
    int motorPins[] = {ENA, IN1, IN2, ENB, IN3, IN4};
    for (int pin : motorPins) {
        lgGpioClaimOutput(chipHandle, 0, pin, 0);
    }

    // Claim sensor pins as inputs
    for (int pin : SENSORS) {
        lgGpioClaimInput(chipHandle, 0, pin);
    }

    std::cout << "Rover running... Press Ctrl+C to stop." << std::endl;

    while (true) {
        // Read sensors (0 = obstacle detected / active-LOW)
        bool farLeft   = (lgGpioRead(chipHandle, SENSORS[0]) == 0);
        bool nearLeft  = (lgGpioRead(chipHandle, SENSORS[1]) == 0);
        bool center    = (lgGpioRead(chipHandle, SENSORS[2]) == 0);
        bool nearRight = (lgGpioRead(chipHandle, SENSORS[3]) == 0);
        bool farRight  = (lgGpioRead(chipHandle, SENSORS[4]) == 0);

        if (center) {
            moveBackward();
            sleepMs(300);
            turnRight();
            sleepMs(400);
        } else if (farLeft || nearLeft) {
            turnRight();
        } else if (farRight || nearRight) {
            turnLeft();
        } else {
            moveForward();
        }

        sleepMs(50);
    }

    stopRover();
    lgGpiochipClose(chipHandle);
    return 0;
}
