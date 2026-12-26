#include "sensor_hal.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <chrono>

bool readMotorCommands(float &leftPwm, float &rightPwm) {
    std::ifstream cmdFile("motor_commands.txt");
    if (!cmdFile.is_open()) return false;
    std::string line, lStr, rStr;
    if (std::getline(cmdFile, line)) {
        std::stringstream ss(line);
        if (std::getline(ss, lStr, ',') && std::getline(ss, rStr, ',')) {
            try {
                leftPwm = std::stof(lStr);
                rightPwm = std::stof(rStr);
                return true;
            } catch (...) {}
        }
    }
    return false;
}

int main() {
    if (!hal_init()) {
        std::cerr << "Failed to initialize C hardware abstraction layer!" << std::endl;
        return 1;
    }

    RoverHardwareState state{};
    float cmdLeft = 0.0f, cmdRight = 0.0f;

    std::ofstream csvFile("raw_telemetry.csv");
    csvFile << "timestamp_ms,distance_cm,temp_c,pressure_hpa,rain,wet,vibration,encoder_ticks,photo_raw\n";
    auto startClock = std::chrono::steady_clock::now();

    std::cout << "C HAL + C++ Telemetry Node Running..." << std::endl;

    while (true) {
        hal_poll_sensors(&state);

        long elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - startClock).count();

        csvFile << elapsedMs << "," << state.distance_cm << "," << state.temp_c << ","
                << state.pressure_hpa << "," << state.rain << "," << state.wet << ","
                << state.vibration << "," << state.encoder_ticks << "," << state.photo_raw << "\n";
        csvFile.flush();

        if (readMotorCommands(cmdLeft, cmdRight)) {
            hal_set_motors(cmdLeft, cmdRight);
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    hal_cleanup();
    return 0;
}
