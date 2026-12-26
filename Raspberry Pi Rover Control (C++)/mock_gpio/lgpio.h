//
// Created by Shawn on 12/26/2026.
//
#pragma once
#include <iostream>

// Mock Raspberry Pi lgpio functions for local PC development & testing

inline int lgGpiochipOpen(int gpioDev) {
    std::cout << "[MOCK GPIO] Opened gpiochip" << gpioDev << std::endl;
    return 0; // Return a valid dummy handle
}

inline int lgGpiochipClose(int handle) {
    std::cout << "[MOCK GPIO] Closed gpiochip" << std::endl;
    return 0;
}

inline int lgGpioClaimOutput(int handle, int lFlags, int gpio, int level) {
    return 0;
}

inline int lgGpioClaimInput(int handle, int lFlags, int gpio) {
    return 0;
}

inline int lgGpioRead(int handle, int gpio) {
    // Returns 1 (clear path / no obstacle) by default
    return 1;
}

inline int lgGpioWrite(int handle, int gpio, int level) {
    std::cout << "[MOCK PIN " << gpio << "] -> " << level << std::endl;
    return 0;
}

inline int lgTxPwm(int handle, int gpio, float pwmFrequency, float pwmDutyCycle, int pwmOffset, int pwmCycles) {
    std::cout << "[MOCK PWM PIN " << gpio << "] Speed -> " << pwmDutyCycle << "%" << std::endl;
    return 0;
}
