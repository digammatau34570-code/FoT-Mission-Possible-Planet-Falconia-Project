import csv
import math
from pathlib import Path

# 1. File Paths
BASE_DIR = Path(r"C:\Users\Shawn\Projects\FoT-Mission-Possible-Project-Falconia-Project\cmake-build-debug")
FORTRAN_CSV_PATH = BASE_DIR / "fortran_results.csv"
VTP_OUTPUT_PATH = BASE_DIR / "rover_fortran_path.vtp"

def build_vtp_from_fortran():
    if not FORTRAN_CSV_PATH.exists():
        print(f"[ERROR] Could not find {FORTRAN_CSV_PATH}. Run send_to_fortran.py first.")
        return

    points = []
    vectors = []
    timestamps = []
    speeds = []
    headings = []
    fused_dists = []
    transmittances = []
    absorbances = []
    left_pwms = []
    right_pwms = []

    with open(FORTRAN_CSV_PATH, "r", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            try:
                ts = float(row["timestamp_ms"]) / 1000.0
                x = float(row["x_m"])
                y = float(row["y_m"])
                z = float(row["z_m"])
                heading_deg = float(row["heading_deg"])
                speed = float(row["speed_mps"])
                fused_dist = float(row["fused_dist_cm"])
                trans = float(row["transmittance"])
                absorb = float(row["absorbance"])
                l_pwm = float(row["left_pwm"])
                r_pwm = float(row["right_pwm"])
            except (ValueError, KeyError):
                continue

            heading_rad = math.radians(heading_deg)
            vx = speed * math.cos(heading_rad)
            vy = speed * math.sin(heading_rad)
            vz = 0.0

            points.append((x, y, z))
            vectors.append((vx, vy, vz))
            timestamps.append(ts)
            speeds.append(speed)
            headings.append(heading_deg)
            fused_dists.append(fused_dist)
            transmittances.append(trans)
            absorbances.append(absorb)
            left_pwms.append(l_pwm)
            right_pwms.append(r_pwm)

    num_pts = len(points)
    if num_pts == 0:
        print("[WARN] No valid rows found in fortran_results.csv.")
        return

    with open(VTP_OUTPUT_PATH, "w", encoding="utf-8") as vtp:
        vtp.write('<?xml version="1.0"?>\n')
        vtp.write('<VTKFile type="PolyData" version="0.1" byte_order="LittleEndian">\n')
        vtp.write('  <PolyData>\n')
        vtp.write(f'    <Piece NumberOfPoints="{num_pts}" NumberOfVerts="0" NumberOfLines="1" NumberOfStrips="0" NumberOfPolys="0">\n')

        # 1. Fortran 3D Odometry & Barometric Altitude Coordinates
        vtp.write('      <Points>\n')
        vtp.write('        <DataArray type="Float32" NumberOfComponents="3" format="ascii">\n')
        for px, py, pz in points:
            vtp.write(f'          {px:.4f} {py:.4f} {pz:.4f}\n')
        vtp.write('        </DataArray>\n')
        vtp.write('      </Points>\n')

        # 2. Continuous Path Line Connectivity
        vtp.write('      <Lines>\n')
        vtp.write('        <DataArray type="Int32" Name="connectivity" format="ascii">\n')
        vtp.write('          ' + ' '.join(str(i) for i in range(num_pts)) + '\n')
        vtp.write('        </DataArray>\n')
        vtp.write('        <DataArray type="Int32" Name="offsets" format="ascii">\n')
        vtp.write(f'          {num_pts}\n')
        vtp.write('        </DataArray>\n')
        vtp.write('      </Lines>\n')

        # 3. Attach Fortran Physics, Control & Spectroscopy Scalars + Velocity Vectors
        vtp.write('      <PointData Scalars="SpectroscopyAbsorbance" Vectors="VelocityVector">\n')

        vtp.write('        <DataArray type="Float32" Name="VelocityVector" NumberOfComponents="3" format="ascii">\n')
        for vx, vy, vz in vectors:
            vtp.write(f'          {vx:.4f} {vy:.4f} {vz:.4f}\n')
        vtp.write('        </DataArray>\n')

        def write_scalar(name: str, values: list[float]):
            vtp.write(f'        <DataArray type="Float32" Name="{name}" format="ascii">\n')
            vtp.write('          ' + ' '.join(f"{v:.4f}" for v in values) + '\n')
            vtp.write('        </DataArray>\n')

        write_scalar("TimeSeconds", timestamps)
        write_scalar("SpectroscopyAbsorbance", absorbances)
        write_scalar("OpticalTransmittance", transmittances)
        write_scalar("KalmanDistanceCm", fused_dists)
        write_scalar("SpeedMps", speeds)
        write_scalar("HeadingDeg", headings)
        write_scalar("LeftMotorPWM", left_pwms)
        write_scalar("RightMotorPWM", right_pwms)

        vtp.write('      </PointData>\n')
        vtp.write('    </Piece>\n')
        vtp.write('  </PolyData>\n')
        vtp.write('</VTKFile>\n')

    print(f"Success! Exported {num_pts} Fortran physics & spectroscopy points to:\n{VTP_OUTPUT_PATH}")

if __name__ == "__main__":
    build_vtp_from_fortran()
