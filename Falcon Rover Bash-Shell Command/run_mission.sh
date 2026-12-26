#!/usr/bin/env bash
set -e

if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "cygwin" || "$OSTYPE" == "win32" ]]; then
    LIB_NAME="rover_math.dll"
    EXE_NAME="PiRover.exe"
    CXX_FLAGS="-Imock_gpio"
    LD_FLAGS=""
else
    LIB_NAME="librover_math.so"
    EXE_NAME="PiRover"
    CXX_FLAGS=""
    LD_FLAGS="-llgpio -lm"
fi

cleanup() {
    echo -e "\n[MISSION] Stopping rover and background pipelines..."
    kill $CPP_PID $CLEAN_PID $FORTRAN_PID 2>/dev/null || true
    wait $CPP_PID $CLEAN_PID $FORTRAN_PID 2>/dev/null || true
    python "Windows PC Data Cleaning and Management/python_to_paraview.py"
    python "Windows PC Database (SQL & T-SQL)/python_to_sql.py" || echo "[WARN] SQL Server skipped."
    exit 0
}
trap cleanup SIGINT SIGTERM

gfortran -shared -fPIC -O2 "Windows PC Computation (Fortran)/rover_decision_making.f90" -o "$LIB_NAME"
mkdir -p cmake-build-debug
gcc -O2 -c "Raspberry Pi Rover Control (C++)/sensor_hal.c" $CXX_FLAGS -o cmake-build-debug/sensor_hal.o
g++ -std=c++17 -O2 "Raspberry Pi Rover Control (C++)/main.cpp" cmake-build-debug/sensor_hal.o $CXX_FLAGS $LD_FLAGS -o "cmake-build-debug/$EXE_NAME"

(cd cmake-build-debug && "./$EXE_NAME") &
CPP_PID=$!
python "Windows PC Data Cleaning and Management/data_cleaning.py" &
CLEAN_PID=$!
python "Windows PC Data Cleaning and Management/python_to_fortran.py" &
FORTRAN_PID=$!

wait
