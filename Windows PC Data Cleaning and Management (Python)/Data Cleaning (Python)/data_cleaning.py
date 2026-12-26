import time
import statistics
from collections import deque
from pathlib import Path

# 1. File Paths
RAW_CSV_PATH = Path(r"C:\Users\Shawn\Projects\FoT-Mission-Possible-Project-Falconia-Project\cmake-build-debug\raw_telemetry.csv")
CLEAN_CSV_PATH = RAW_CSV_PATH.parent / "clean_telemetry.csv"

# 2. Sliding windows for real-time noise & outlier filtering
dist_window = deque(maxlen=5)    # Median filter drops ultrasonic 999.0 spikes
temp_window = deque(maxlen=3)    # Moving average smooths temperature jitter
press_window = deque(maxlen=3)   # Moving average smooths barometer jitter
photo_window = deque(maxlen=3)
last_valid_dist = 400.0

def clean_row(raw_parts: list[str]) -> dict | None:
    """Parses a raw CSV row and filters out sensor noise/outliers."""
    global last_valid_dist
    if len(raw_parts) != 8:
        return None

    try:
        timestamp_ms = int(raw_parts[0])
        raw_dist = float(raw_parts[1])
        raw_temp = float(raw_parts[2])
        raw_press = float(raw_parts[3])
        rain = int(raw_parts[4])
        wet = int(raw_parts[5])
        vibration = int(raw_parts[6])
        ticks = int(raw_parts[7])
    except ValueError:
        return None  # Skip partial/corrupted lines if read mid-write

    # Filter ultrasonic outliers (valid HC-SR04 range is 2 cm to 400 cm)
    if 2.0 <= raw_dist <= 400.0:
        dist_window.append(raw_dist)

    if dist_window:
        clean_dist = float(statistics.median(dist_window))
        last_valid_dist = clean_dist
    else:
        clean_dist = last_valid_dist

    # Smooth temperature and barometric pressure with a 3-sample moving average
    if -40.0 <= raw_temp <= 85.0:
        temp_window.append(raw_temp)
    clean_temp = float(statistics.mean(temp_window)) if temp_window else raw_temp

    if 300.0 <= raw_press <= 1100.0:
        press_window.append(raw_press)
    clean_press = float(statistics.mean(press_window)) if press_window else raw_press

    # Add at top with other deques:

    # Inside clean_row(raw_parts):
    if len(raw_parts) != 9:
        return None
    # ... parse existing 8 columns, then:
    raw_photo = float(raw_parts[8])
    if 0.0 <= raw_photo <= 32767.0:
        photo_window.append(raw_photo)
    clean_photo = float(statistics.mean(photo_window)) if photo_window else raw_photo
    # Include "photo_raw": round(clean_photo, 1) in returned dict and clean_telemetry.csv header/rows


    return {
        "timestamp_ms": timestamp_ms,
        "distance_cm": round(clean_dist, 2),
        "temp_c": round(clean_temp, 2),
        "pressure_hpa": round(clean_press, 2),
        "rain": rain,
        "wet": wet,
        "vibration": vibration,
        "ticks": ticks
    }

def tail_and_clean():
    print(f"Waiting for {RAW_CSV_PATH} to be created by C++...")
    while not RAW_CSV_PATH.exists():
        time.sleep(0.2)

    print(f"Connected! Cleaning telemetry and saving to {CLEAN_CSV_PATH}...\n")

    with open(RAW_CSV_PATH, "r", encoding="utf-8") as raw_f, \
            open(CLEAN_CSV_PATH, "w", encoding="utf-8", newline="") as clean_f:

        # Skip raw header and write clean header
        raw_f.readline()
        clean_f.write("timestamp_ms,distance_cm,temp_c,pressure_hpa,rain,wet,vibration,encoder_ticks\n")
        clean_f.flush()

        while True:
            where = raw_f.tell()
            line = raw_f.readline()

            # Reset if C++ restarts and truncates raw_telemetry.csv
            if RAW_CSV_PATH.stat().st_size < where:
                print("\n[INFO] Raw CSV restarted by C++ process. Resetting clean stream...")
                raw_f.seek(0)
                raw_f.readline()
                dist_window.clear()
                temp_window.clear()
                press_window.clear()

                clean_f.seek(0)
                clean_f.truncate()
                clean_f.write("timestamp_ms,distance_cm,temp_c,pressure_hpa,rain,wet,vibration,encoder_ticks\n")
                clean_f.flush()
                continue

            if not line or not line.endswith("\n"):
                raw_f.seek(where)
                time.sleep(0.05)
                continue

            cleaned = clean_row(line.strip().split(","))
            if not cleaned:
                continue

            # Write cleaned row to clean_telemetry.csv
            clean_line = (
                f"{cleaned['timestamp_ms']},"
                f"{cleaned['distance_cm']},"
                f"{cleaned['temp_c']},"
                f"{cleaned['pressure_hpa']},"
                f"{cleaned['rain']},"
                f"{cleaned['wet']},"
                f"{cleaned['vibration']},"
                f"{cleaned['ticks']}\n"
            )
            clean_f.write(clean_line)
            clean_f.flush()

            print(
                f"[CLEANED {cleaned['timestamp_ms']}ms] "
                f"Dist: {cleaned['distance_cm']:6.2f}cm | "
                f"Temp: {cleaned['temp_c']:5.2f}C | "
                f"Press: {cleaned['pressure_hpa']:7.2f}hPa | "
                f"Ticks: {cleaned['ticks']:4d}"
            )

if __name__ == "__main__":
    try:
        tail_and_clean()
    except KeyboardInterrupt:
        print("\nStopped telemetry cleaner.")
