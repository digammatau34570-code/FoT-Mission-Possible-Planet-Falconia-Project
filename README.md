# Project Falconia — Autonomous Multi-Sensor Planetary Rover

A closed-loop, multi-language robotics telemetry, physics computation, and 3D scientific visualization pipeline built for Raspberry Pi hardware (with offline PC hardware simulation).

The system combines low-level **C++** hardware I/O, **Python** real-time stream cleaning, **Fortran** kinematics and spectroscopy modeling, and downstream **ParaView**, **SQL Server**, and **MATLAB** analytics.

---

## System Architecture

```text
[SunFounder Sensors] ──▶ main.cpp (C++ / lgpio) ──▶ raw_telemetry.csv
                                                           │
  ┌── motor_commands.txt ◀── python_to_fortran.py ◀── data_cleaning.py (Python)
  │                                │
  ▼                                ▼
[L298N Motors]         rover_decision_making.f90 (Fortran Physics & Control)
                                   │
                                   ▼
                         fortran_results.csv
                          ├──▶ python_to_paraview.py ──▶ rover_fortran_path.vtp (3D ParaView)
                          ├──▶ python_to_sql.py      ──▶ SQL Server (NASADB)
                          └──▶ plot_rover_mission.m  ──▶ MATLAB Telemetry Dashboard
```

---

## Hardware & Pinout (Raspberry Pi BCM)

| Component | Interface | Raspberry Pi Pin (BCM) | Notes |
| :--- | :--- | :--- | :--- |
| **L298N Motor Driver** | GPIO / PWM | `ENA=12`, `IN1=17`, `IN2=27`, `ENB=18`, `IN3=22`, `IN4=23` | Hardware PWM speed control (`-100%` to `+100%`) |
| **Ultrasonic (HC-SR04)** | Digital GPIO | `TRIG=24`, `ECHO=25` | Use a `1kΩ / 2kΩ` voltage divider on `ECHO` (`5V → 3.3V`) |
| **Raindrop Sensor** | Digital GPIO | `GPIO 5` | Active-LOW (`0` = rain detected) |
| **Humitor / Moisture** | Digital GPIO | `GPIO 6` | Active-LOW (`0` = moisture detected) |
| **Vibration Switch** | Digital GPIO | `GPIO 13` | Active-HIGH (`1` = impact/shock detected) |
| **Rotary Encoder** | Digital GPIO | `CLK=19`, `DT=26` | Wheel tick odometry |
| **BMP180 Barometer** | I2C Bus 1 | `SDA=GPIO 2`, `SCL=GPIO 3` (`0x77`) | Ambient temperature & barometric pressure |
| **Photoresistor (LDR)** | I2C ADC (ADS1115) | `SDA=GPIO 2`, `SCL=GPIO 3` (`0x48`) | 16-bit optical intensity for spectroscopy |

---

## Repository Structure

* **`main.cpp`** — Real-time C++ hardware driver using `lgpio` (includes `mock_gpio/lgpio.h` for offline Windows/macOS development). Reads all sensors to `raw_telemetry.csv` and executes signed PWM commands from `motor_commands.txt`.
* **`Data Cleaning/data_cleaning.py`** — Tails `raw_telemetry.csv` in real time, applies sliding-window median and moving-average filters to eliminate ultrasonic spikes and barometer jitter, and outputs `clean_telemetry.csv`.
* **`Connection/python_to_fortran.py`** — `ctypes` bridge that streams cleaned telemetry into the compiled Fortran shared library, sends computed motor PWM commands back to C++, and logs state vectors to `fortran_results.csv`.
* **`Windows PC Computation/rover_decision_making.f90`** — Fortran module (`iso_c_binding`) computing:
    * **Hypsometric Barometric Altitude** (`z_m`)
    * **1D Kalman Sensor Fusion** (`fused_dist_cm`)
    * **Beer-Lambert Optical Transmittance & Absorbance** (`transmittance`, `absorbance`)
    * **2D Differential-Drive Dead-Reckoning Odometry** (`x_m`, `y_m`, `heading_deg`, `speed_mps`)
    * **Proportional Obstacle Avoidance & Hazard Safety Law**
* **`Connection/python_to_paraview.py`** — Exports `fortran_results.csv` into an ASCII VTK PolyData file (`rover_fortran_path.vtp`) with 3D trajectory lines, velocity vectors, and scalar telemetry fields.
* **`Connection/python_to_sql.py`** — Uploads mission telemetry and Fortran outputs into SQL Server (`NASADB.dbo.RoverMissionTelemetry`).
* **`Windows PC Graphing and Display (MATLAB)/plot_rover_mission.m`** — MATLAB / MATLAB Online script generating a 3D trajectory plot color-coded by optical absorbance alongside a 4-panel time-series telemetry dashboard.

---

## Quick Start

### 1. Prerequisites
* **C++ & Fortran Compilers:** `g++` (C++17) and `gfortran` (via MSYS2/MinGW on Windows or `apt` on Raspberry Pi OS)
* **Raspberry Pi GPIO Library:** `sudo apt install liblgpio-dev` (automatically mocked on Windows/macOS via `mock_gpio/`)
* **Python 3.10+:** `pip install pandas sqlalchemy pyodbc`

### 2. Compile & Run Closed-Loop Pipeline
```bash
# 1. Compile Fortran physics & spectroscopy library
gfortran -shared -fPIC -O2 "Windows PC Computation/rover_decision_making.f90" -o librover_math.so  # Use rover_math.dll on Windows

# 2. Compile C++ hardware driver
mkdir -p cmake-build-debug
g++ -std=c++17 -O2 main.cpp -Imock_gpio -o cmake-build-debug/PiRover.exe  # Use -llgpio instead of -Imock_gpio on Pi

# 3. Launch C++ driver, Python cleaner, and Fortran bridge
(cd cmake-build-debug && ./PiRover.exe) &
python "Data Cleaning/data_cleaning.py" &
python "Connection/python_to_fortran.py" &
```

### 3. Post-Mission Visualization & Archival
* **ParaView:** Run `python "Connection/python_to_paraview.py"`, open `rover_fortran_path.vtp` in ParaView, and click **Apply**.
* **SQL Server:** Run `python "Connection/python_to_sql.py"` to push results to `NASADB`.
* **MATLAB Online:** Upload `fortran_results.csv` and `plot_rover_mission.m` to MATLAB Drive and click **Run**.
