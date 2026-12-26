#include <lgpio.h>
#include <iostream>
#include <fstream>   // <--- CSV: Required for file output
#include <thread>
#include <chrono>
#include <cstdint>

// --- Motor Pins (BCM) ---
constexpr int ENA = 12, IN1 = 17, IN2 = 27;
constexpr int ENB = 18, IN3 = 22, IN4 = 23;
constexpr float MOTOR_SPEED = 65.0f;
constexpr int PWM_FREQ = 1000;

// --- Sensor Pins (BCM) ---
constexpr int US_TRIG = 24;
constexpr int US_ECHO = 25;
constexpr int RAIN_PIN = 5;       // Active LOW (0 = rain)
constexpr int HUMITOR_PIN = 6;    // Active LOW (0 = moisture)
constexpr int VIBRATION_PIN = 13; // Active HIGH (1 = shock/vibration)
constexpr int ENC_CLK = 19;
constexpr int ENC_DT = 26;

// --- BMP180 I2C Constants ---
constexpr int BMP180_ADDR = 0x77;

struct SensorData {
    float distanceCm = 0.0f;
    bool isRaining = false;
    bool isHumidWet = false;
    bool vibrationDetected = false;
    long encoderTicks = 0;
    float temperatureC = 0.0f;
    float pressureHpa = 0.0f;
};

int gpioHandle = -1;
int i2cHandle = -1;
int lastEncClk = 0;

void sleepMs(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

void sleepUs(int us) {
    std::this_thread::sleep_for(std::chrono::microseconds(us));
}

// --- Motor Controls ---
void setSpeed(float leftPct, float rightPct) {
    lgTxPwm(gpioHandle, ENA, PWM_FREQ, leftPct, 0, 0);
    lgTxPwm(gpioHandle, ENB, PWM_FREQ, rightPct, 0, 0);
}

void moveForward() {
    setSpeed(MOTOR_SPEED, MOTOR_SPEED);
    lgGpioWrite(gpioHandle, IN1, 1); lgGpioWrite(gpioHandle, IN2, 0);
    lgGpioWrite(gpioHandle, IN3, 1); lgGpioWrite(gpioHandle, IN4, 0);
}

void moveBackward() {
    setSpeed(MOTOR_SPEED, MOTOR_SPEED);
    lgGpioWrite(gpioHandle, IN1, 0); lgGpioWrite(gpioHandle, IN2, 1);
    lgGpioWrite(gpioHandle, IN3, 0); lgGpioWrite(gpioHandle, IN4, 1);
}

void turnRight() {
    setSpeed(MOTOR_SPEED, MOTOR_SPEED);
    lgGpioWrite(gpioHandle, IN1, 1); lgGpioWrite(gpioHandle, IN2, 0);
    lgGpioWrite(gpioHandle, IN3, 0); lgGpioWrite(gpioHandle, IN4, 1);
}

void stopRover() {
    setSpeed(0.0f, 0.0f);
}

// --- Sensor Reading Functions ---
float readUltrasonicCm() {
    lgGpioWrite(gpioHandle, US_TRIG, 0);
    sleepUs(2);
    lgGpioWrite(gpioHandle, US_TRIG, 1);
    sleepUs(10);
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
        if (lgGpioRead(gpioHandle, ENC_DT) != currentClk) {
            ticks++;
        } else {
            ticks--;
        }
    }
    lastEncClk = currentClk;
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
    SensorData sensors;

    // <--- CSV: Open file and write column headers
    std::ofstream csvFile("raw_telemetry.csv");
    csvFile << "timestamp_ms,distance_cm,temp_c,pressure_hpa,rain,wet,vibration,encoder_ticks\n";
    auto startClock = std::chrono::steady_clock::now();

    std::cout << "Multi-Sensor Rover Started (Logging to raw_telemetry.csv)..." << std::endl;

    while (true) {
        sensors.distanceCm = readUltrasonicCm();
        sensors.isRaining = (lgGpioRead(gpioHandle, RAIN_PIN) == 0);
        sensors.isHumidWet = (lgGpioRead(gpioHandle, HUMITOR_PIN) == 0);
        sensors.vibrationDetected = (lgGpioRead(gpioHandle, VIBRATION_PIN) == 1);
        updateRotaryEncoder(sensors.encoderTicks);
        readBmp180(sensors.temperatureC, sensors.pressureHpa);

        // <--- CSV: Calculate elapsed milliseconds and write row
        auto now = std::chrono::steady_clock::now();
        long elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - startClock).count();

        csvFile << elapsedMs << ","
                << sensors.distanceCm << ","
                << sensors.temperatureC << ","
                << sensors.pressureHpa << ","
                << sensors.isRaining << ","
                << sensors.isHumidWet << ","
                << sensors.vibrationDetected << ","
                << sensors.encoderTicks << "\n";
        csvFile.flush(); // Ensures Python can read new lines immediately without buffering lag

        std::cout << "Dist: " << sensors.distanceCm << "cm | "
                  << "Temp: " << sensors.temperatureC << "C | "
                  << "Press: " << sensors.pressureHpa << "hPa | "
                  << "Rain: " << sensors.isRaining << " | "
                  << "Wet: " << sensors.isHumidWet << " | "
                  << "Vib: " << sensors.vibrationDetected << " | "
                  << "Ticks: " << sensors.encoderTicks << std::endl;

        if (sensors.isRaining || sensors.isHumidWet) {
            std::cout << "[ALERT] Water/Rain detected! Stopping rover." << std::endl;
            stopRover();
        } else if (sensors.vibrationDetected) {
            std::cout << "[ALERT] Impact/Vibration! Backing up." << std::endl;
            moveBackward();
            sleepMs(400);
            stopRover();
        } else if (sensors.distanceCm < 25.0f) {
            std::cout << "[NAV] Obstacle ahead! Turning right." << std::endl;
            moveBackward();
            sleepMs(250);
            turnRight();
            sleepMs(400);
        } else {
            moveForward();
        }

        sleepMs(100);
    }

    csvFile.close();
    stopRover();
    lgI2cClose(i2cHandle);
    lgGpiochipClose(gpioHandle);
    return 0;
}
