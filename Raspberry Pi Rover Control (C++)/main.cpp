#include <lgpio.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cmath>
#include <thread>
#include <chrono>
#include <cstdint>

// --- Motor Pins (BCM) ---
constexpr int ENA = 12, IN1 = 17, IN2 = 27;
constexpr int ENB = 18, IN3 = 22, IN4 = 23;
constexpr int PWM_FREQ = 1000;

// --- Sensor Pins (BCM) ---
constexpr int US_TRIG = 24;
constexpr int US_ECHO = 25;
constexpr int RAIN_PIN = 5;
constexpr int HUMITOR_PIN = 6;
constexpr int VIBRATION_PIN = 13;
constexpr int ENC_CLK = 19;
constexpr int ENC_DT = 26;
// Add near BMP180_ADDR at the top of main.cpp:
constexpr int ADS1115_ADDR = 0x48;
int adcHandle = -1;


constexpr int BMP180_ADDR = 0x77;

int gpioHandle = -1;
int i2cHandle = -1;
int lastEncClk = 0;

void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
void sleepUs(int us) { std::this_thread::sleep_for(std::chrono::microseconds(us)); }

// --- Drive Motors Using Signed PWM (-100.0% to +100.0% from Fortran) ---
void applyMotorCommands(float leftPwm, float rightPwm) {
    // Left Motor Direction & Speed
    if (leftPwm > 0.5f) {
        lgGpioWrite(gpioHandle, IN1, 1);
        lgGpioWrite(gpioHandle, IN2, 0);
    } else if (leftPwm < -0.5f) {
        lgGpioWrite(gpioHandle, IN1, 0);
        lgGpioWrite(gpioHandle, IN2, 1);
    } else {
        lgGpioWrite(gpioHandle, IN1, 0);
        lgGpioWrite(gpioHandle, IN2, 0);
    }
    lgTxPwm(gpioHandle, ENA, PWM_FREQ, std::min(100.0f, std::abs(leftPwm)), 0, 0);

    // Right Motor Direction & Speed
    if (rightPwm > 0.5f) {
        lgGpioWrite(gpioHandle, IN3, 1);
        lgGpioWrite(gpioHandle, IN4, 0);
    } else if (rightPwm < -0.5f) {
        lgGpioWrite(gpioHandle, IN3, 0);
        lgGpioWrite(gpioHandle, IN4, 1);
    } else {
        lgGpioWrite(gpioHandle, IN3, 0);
        lgGpioWrite(gpioHandle, IN4, 0);
    }
    lgTxPwm(gpioHandle, ENB, PWM_FREQ, std::min(100.0f, std::abs(rightPwm)), 0, 0);
}

// --- Read Latest Motor Command Sent by Python/Fortran ---
bool readMotorCommands(float &leftPwm, float &rightPwm) {
    std::ifstream cmdFile("motor_commands.txt");
    if (!cmdFile.is_open()) return false;

    std::string line;
    if (std::getline(cmdFile, line)) {
        std::stringstream ss(line);
        std::string leftStr, rightStr;
        if (std::getline(ss, leftStr, ',') && std::getline(ss, rightStr, ',')) {
            try {
                leftPwm = std::stof(leftStr);
                rightPwm = std::stof(rightStr);
                return true;
            } catch (...) {
                return false;
            }
        }
    }
    return false;
}

// --- Sensor Readers ---
float readUltrasonicCm() {
    lgGpioWrite(gpioHandle, US_TRIG, 0); sleepUs(2);
    lgGpioWrite(gpioHandle, US_TRIG, 1); sleepUs(10);
    lgGpioWrite(gpioHandle, US_TRIG, 0);

    uint64_t timeout = lguTimestamp() + 30000000ULL;
    while (lgGpioRead(gpioHandle, US_ECHO) == 0) {
        if (lguTimestamp() > timeout) return 999.0f;
    }
    uint64_t startTime = lguTimestamp();

    timeout = startTime + 30000000ULL;
    while (lgGpioRead(gpioHandle, US_ECHO) == 1) {
        if (lguTimestamp() > timeout) return 999.0f;
    }
    uint64_t endTime = lguTimestamp();

    double durationUs = static_cast<double>(endTime - startTime) / 1000.0;
    return static_cast<float>((durationUs * 0.0343) / 2.0);
}

void updateRotaryEncoder(long &ticks) {
    int currentClk = lgGpioRead(gpioHandle, ENC_CLK);
    if (currentClk != lastEncClk && currentClk == 1) {
        if (lgGpioRead(gpioHandle, ENC_DT) != currentClk) ticks++;
        else ticks--;
    }
    lastEncClk = currentClk;
}
int readPhotoresistorRaw() {
    if (adcHandle < 0) return 0;
    // Configure ADS1115: Single-shot mode, AIN0, +/-4.096V range, 128 SPS (0xC383)
    lgI2cWriteWordData(adcHandle, 0x01, 0x83C3); // Byte-swapped for little-endian I2C
    sleepMs(8);
    int raw = lgI2cReadWordData(adcHandle, 0x00);
    // Swap endianness from ADS1115 big-endian to host int16
    int16_t val = static_cast<int16_t>(((raw & 0xFF) << 8) | ((raw >> 8) & 0xFF));
    return (val < 0) ? 0 : val;
}

void readBmp180(float &tempC, float &pressureHpa) {
    if (i2cHandle < 0) return;
    lgI2cWriteByteData(i2cHandle, 0xF4, 0x2E);
    sleepMs(5);
    int rawTemp = lgI2cReadWordData(i2cHandle, 0xF6);
    uint16_t ut = static_cast<uint16_t>(((rawTemp & 0xFF) << 8) | ((rawTemp >> 8) & 0xFF));

    lgI2cWriteByteData(i2cHandle, 0xF4, 0x34);
    sleepMs(5);
    int rawPress = lgI2cReadWordData(i2cHandle, 0xF6);
    uint16_t up = static_cast<uint16_t>(((rawPress & 0xFF) << 8) | ((rawPress >> 8) & 0xFF));

    tempC = static_cast<float>(ut) / 1000.0f;
    pressureHpa = 1013.25f + (static_cast<float>(up - 27000) / 100.0f);
}

int main() {
    gpioHandle = lgGpiochipOpen(4);
    if (gpioHandle < 0) gpioHandle = lgGpiochipOpen(0);
    i2cHandle = lgI2cOpen(1, BMP180_ADDR, 0);

    int outputs[] = {ENA, IN1, IN2, ENB, IN3, IN4, US_TRIG};
    for (int pin : outputs) lgGpioClaimOutput(gpioHandle, 0, pin, 0);

    int inputs[] = {US_ECHO, RAIN_PIN, HUMITOR_PIN, VIBRATION_PIN, ENC_CLK, ENC_DT};
    for (int pin : inputs) lgGpioClaimInput(gpioHandle, 0, pin);

    lastEncClk = lgGpioRead(gpioHandle, ENC_CLK);
    long encoderTicks = 0;
    float cmdLeftPwm = 0.0f, cmdRightPwm = 0.0f;

    std::ofstream csvFile("raw_telemetry.csv");
    csvFile << "timestamp_ms,distance_cm,temp_c,pressure_hpa,rain,wet,vibration,encoder_ticks\n";
    auto startClock = std::chrono::steady_clock::now();

    std::cout << "C++ Hardware Loop Running (Closed-Loop with Fortran)..." << std::endl;

    while (true) {
        // 1. Read hardware sensors
        float distCm = readUltrasonicCm();
        bool isRaining = (lgGpioRead(gpioHandle, RAIN_PIN) == 0);
        bool isWet = (lgGpioRead(gpioHandle, HUMITOR_PIN) == 0);
        bool vibDetected = (lgGpioRead(gpioHandle, VIBRATION_PIN) == 1);
        updateRotaryEncoder(encoderTicks);

        float tempC = 0.0f, pressHpa = 0.0f;
        readBmp180(tempC, pressHpa);

        // 2. Write raw telemetry to CSV for Python cleaner
        auto now = std::chrono::steady_clock::now();
        long elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - startClock).count();

        csvFile << elapsedMs << "," << distCm << "," << tempC << "," << pressHpa << ","
                << isRaining << "," << isWet << "," << vibDetected << "," << encoderTicks << "\n";
        csvFile.flush();

        // 3. Read latest PWM commands returned by Fortran and drive motors
        if (readMotorCommands(cmdLeftPwm, cmdRightPwm)) {
            applyMotorCommands(cmdLeftPwm, cmdRightPwm);
            std::cout << "[" << elapsedMs << "ms] Executing Fortran PWM -> L: "
                      << cmdLeftPwm << "%, R: " << cmdRightPwm << "%" << std::endl;
        }

        sleepMs(50);
    }

    applyMotorCommands(0.0f, 0.0f);
    csvFile.close();
    lgI2cClose(i2cHandle);
    lgGpiochipClose(gpioHandle);
    return 0;
}
