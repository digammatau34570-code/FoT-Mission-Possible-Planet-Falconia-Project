#!/usr/bin/env bash
set -e

# Detect OS so it works on both Windows (Git Bash / MSYS2) and Raspberry Pi (Linux)
if [[ "$OSTYPE" == "msys" || "$OSTYPE" == "cygwin" || "$OSTYPE" == "win32" ]]; then
    LIB_NAME="rover_math.dll"
    EXE_NAME="PiRover.exe"
    CXX_FLAGS="-Imock_gpio"
    LD_FLAGS=""
else
    LIB_NAME="librover_math.so"
    EXE_NAME="PiRover"
    CXX_FLAGS=""
    LD_FLAGS="-llgpio"
fi

# Clean up all background processes automatically when you press Ctrl+C
cleanup() {
    echo ""
    echo "[MISSION] Stopping rover and background pipelines..."
    kill $CPP_PID $CLEAN_PID $FORTRAN_PID 2>/dev/null || true
    wait $CPP_PID $CLEAN_PID $FORTRAN_PID 2>/dev/null || true

    echo "[POST-PROCESSING] Exporting 3D trajectory to ParaView (.vtp)..."
    python export_paraview.py

    echo "[POST-PROCESSING] Uploading mission telemetry to SQL Server..."
    python python_to_sql.py || echo "[WARN] SQL Server skipped or unreachable on this machine."

    echo "[MISSION] Complete!"
    exit 0
}
trap cleanup SIGINT SIGTERM

echo "=== 1. Compiling Fortran Physics & Spectroscopy Library ==="
gfortran -shared -fPIC -O2 rover_math.f90 -o "$LIB_NAME"

echo "=== 2. Compiling C++ Hardware Driver ==="
mkdir -p cmake-build-debug
g++ -std=c++17 -O2 main.cpp $CXX_FLAGS $LD_FLAGS -o "cmake-build-debug/$EXE_NAME"

echo "=== 3. Starting Closed-Loop Rover Pipeline (Press Ctrl+C to Stop & Export) ==="
# Run C++ inside cmake-build-debug so raw_telemetry.csv and motor_commands.txt stay in the expected folder
(cd cmake-build-debug && "./$EXE_NAME") &
CPP_PID=$!

python clean_stream.py &
CLEAN_PID=$!

python send_to_fortran.py &
FORTRAN_PID=$!

# Keep script alive until Ctrl+C
wait
