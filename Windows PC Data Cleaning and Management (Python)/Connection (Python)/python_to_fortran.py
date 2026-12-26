import ctypes
import os
import platform
import time
from pathlib import Path

# 1. File Paths
BASE_DIR = Path(r"C:\Users\Shawn\Projects\FoT-Mission-Possible-Project-Falconia-Project\cmake-build-debug")
CLEAN_CSV_PATH = BASE_DIR / "clean_telemetry.csv"
CMD_FILE_PATH = BASE_DIR / "motor_commands.txt"
CMD_TMP_PATH = BASE_DIR / "motor_commands.tmp"
FORTRAN_CSV_PATH = BASE_DIR / "fortran_results.csv"

LIB_NAME = "rover_math.dll" if platform.system() == "Windows" else "librover_math.so"
LIB_PATH = Path(__file__).parent / LIB_NAME

# 2. Load compiled Fortran shared library
fortran_lib = ctypes.CDLL(str(LIB_PATH.resolve()))

fortran_lib.reset_rover_state.argtypes = []
fortran_lib.compute_rover_step.argtypes = [
    # 9 Inputs: timestamp_ms, dist_cm, temp_c, press_hpa, ticks, photo_raw, rain, wet, vib
    ctypes.c_int, ctypes.c_float, ctypes.c_float, ctypes.c_float, ctypes.c_int, ctypes.c_float,
    ctypes.c_bool, ctypes.c_bool, ctypes.c_bool,
    # 10 Outputs: left_pwm, right_pwm, out_x, out_y, out_z, out_heading_deg, out_speed_mps, out_fused_dist, out_transmittance, out_absorbance
    ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float),
    ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float),
    ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float),
    ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float), ctypes.POINTER(ctypes.c_float)
]

def send_motor_command_to_cpp(left_pwm: float, right_pwm: float):
    """Writes motor speeds atomically so C++ never reads a half-written file."""
    with open(CMD_TMP_PATH, "w", encoding="utf-8") as tmp:
        tmp.write(f"{left_pwm:.2f},{right_pwm:.2f}\n")
    os.replace(CMD_TMP_PATH, CMD_FILE_PATH)

def run_fortran_bridge():
    print(f"Waiting for {CLEAN_CSV_PATH}...")
    while not CLEAN_CSV_PATH.exists():
        time.sleep(0.2)

    fortran_lib.reset_rover_state()
    print("Connected! Streaming to Fortran -> Sending PWM back to C++...\n")

    left_pwm = ctypes.c_float()
    right_pwm = ctypes.c_float()
    pos_x = ctypes.c_float()
    pos_y = ctypes.c_float()
    pos_z = ctypes.c_float()
    heading_deg = ctypes.c_float()
    speed_mps = ctypes.c_float()
    fused_dist = ctypes.c_float()
    transmittance = ctypes.c_float()
    absorbance = ctypes.c_float()

    header_str = (
        "timestamp_ms,x_m,y_m,z_m,heading_deg,speed_mps,"
        "fused_dist_cm,transmittance,absorbance,left_pwm,right_pwm\n"
    )

    with open(CLEAN_CSV_PATH, "r", encoding="utf-8") as f, \
            open(FORTRAN_CSV_PATH, "w", encoding="utf-8", newline="") as out_csv:

        f.readline()  # Skip header
        out_csv.write(header_str)
        out_csv.flush()

        while True:
            where = f.tell()
            line = f.readline()

            if CLEAN_CSV_PATH.stat().st_size < where:
                print("\n[INFO] Clean CSV restarted. Resetting Fortran state...")
                fortran_lib.reset_rover_state()
                f.seek(0)
                f.readline()
                out_csv.seek(0)
                out_csv.truncate()
                out_csv.write(header_str)
                out_csv.flush()
                continue

            if not line or not line.endswith("\n"):
                f.seek(where)
                time.sleep(0.05)
                continue

            parts = line.strip().split(",")
            if len(parts) != 9:
                continue

            try:
                timestamp_ms = int(parts[0])
                dist_cm = float(parts[1])
                temp_c = float(parts[2])
                press_hpa = float(parts[3])
                rain = bool(int(parts[4]))
                wet = bool(int(parts[5]))
                vibration = bool(int(parts[6]))
                ticks = int(parts[7])
                photo_raw = float(parts[8])
            except ValueError:
                continue

            # 1. Run Fortran physics, spectroscopy & control step
            fortran_lib.compute_rover_step(
                timestamp_ms, dist_cm, temp_c, press_hpa, ticks, photo_raw,
                rain, wet, vibration,
                ctypes.byref(left_pwm), ctypes.byref(right_pwm),
                ctypes.byref(pos_x), ctypes.byref(pos_y), ctypes.byref(pos_z),
                ctypes.byref(heading_deg), ctypes.byref(speed_mps),
                ctypes.byref(fused_dist), ctypes.byref(transmittance), ctypes.byref(absorbance)
            )

            # 2. Send computed motor speeds back to C++
            send_motor_command_to_cpp(left_pwm.value, right_pwm.value)

            # 3. Save physics & spectroscopy telemetry for ParaView
            out_csv.write(
                f"{timestamp_ms},{pos_x.value:.4f},{pos_y.value:.4f},{pos_z.value:.4f},"
                f"{heading_deg.value:.2f},{speed_mps.value:.3f},{fused_dist.value:.2f},"
                f"{transmittance.value:.4f},{absorbance.value:.4f},"
                f"{left_pwm.value:.2f},{right_pwm.value:.2f}\n"
            )
            out_csv.flush()

            print(
                f"[{timestamp_ms}ms] Pose: ({pos_x.value:5.2f}, {pos_y.value:5.2f}, {pos_z.value:5.2f}) | "
                f"Abs: {absorbance.value:5.3f} | "
                f"PWM -> L: {left_pwm.value:5.1f}%, R: {right_pwm.value:5.1f}%"
            )

if __name__ == "__main__":
    try:
        run_fortran_bridge()
    except KeyboardInterrupt:
        send_motor_command_to_cpp(0.0, 0.0)
        print("\nStopped Fortran bridge (sent 0% stop command to C++).")
