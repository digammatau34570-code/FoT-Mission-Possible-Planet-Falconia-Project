#pragma once
#include <iostream>
#include <cstdint>
#include <chrono>

inline int lgGpiochipOpen(int gpioDev) {
    std::cout << "[MOCK GPIO] Opened gpiochip" << gpioDev << std::endl;
    return 0;
}

inline int lgGpiochipClose(int handle) { return 0; }
inline int lgGpioClaimOutput(int handle, int lFlags, int gpio, int level) { return 0; }
inline int lgGpioClaimInput(int handle, int lFlags, int gpio) { return 0; }

inline int lgGpioRead(int handle, int gpio) {
    if (gpio == 25) return 0;             // Ultrasonic ECHO stays LOW (no hang)
    if (gpio == 5 || gpio == 6) return 1; // Rain & Humitor clear (active-LOW)
    return 0;
}

inline int lgGpioWrite(int handle, int gpio, int level) { return 0; }
inline int lgTxPwm(int handle, int gpio, float pwmFreq, float dutyCycle, int offset, int cycles) { return 0; }

inline uint64_t lguTimestamp() {
    auto now = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::nanoseconds>(now).count();
}

inline int lgI2cOpen(int i2cDev, int i2cAddr, int i2cFlags) {
    std::cout << "[MOCK I2C] Opened bus " << i2cDev << " at 0x" << std::hex << i2cAddr << std::dec << std::endl;
    return 1;
}

inline int lgI2cReadWordData(int handle, int i2cReg) {
    if (i2cReg == 0x00) return 0x4000; // Simulated ADS1115 16-bit ADC light reading
    if (i2cReg == 0xF6) return 0x6C00; // Simulated BMP180 raw temp/pressure
    return 0x1234;
}


inline int lgI2cClose(int handle) { return 0; }
inline int lgI2cWriteByteData(int handle, int i2cReg, int bVal) { return 0; }
inline int lgI2cReadWordData(int handle, int i2cReg) { return 0x6C00; }
