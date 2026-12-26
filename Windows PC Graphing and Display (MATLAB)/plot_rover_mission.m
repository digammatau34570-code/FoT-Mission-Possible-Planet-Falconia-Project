%% Load Uploaded Rover Telemetry Data in MATLAB Online
fortranFile = "fortran_results.csv";
cleanFile   = "clean_telemetry.csv";

if ~isfile(fortranFile)
    error("Upload 'fortran_results.csv' to your Current Folder in MATLAB Online first.");
end

T = readtable(fortranFile);
timeSec = T.timestamp_ms / 1000.0;

%% Figure 1: 3D Rover Trajectory & Spectroscopy Absorbance
figure("Name", "3D Rover Trajectory & Spectroscopy", "Color", "w");

scatter3(T.x_m, T.y_m, T.z_m, 45, T.absorbance, "filled");
hold on;
plot3(T.x_m, T.y_m, T.z_m, "k-", "LineWidth", 1.0);

plot3(T.x_m(1), T.y_m(1), T.z_m(1), "go", "MarkerSize", 10, "MarkerFaceColor", "g");
plot3(T.x_m(end), T.y_m(end), T.z_m(end), "rs", "MarkerSize", 10, "MarkerFaceColor", "r");

cb = colorbar;
cb.Label.String = "Spectroscopy Absorbance (A)";
colormap(turbo);
grid on;
xlabel("X Position (m)");
ylabel("Y Position (m)");
zlabel("Relative Altitude Z (m)");
title("3D Dead-Reckoning Trajectory Colored by Optical Absorbance");
legend("Sensor Sample", "Trajectory", "Start", "End", "Location", "best");

%% Figure 2: Multi-Panel Time-Series Telemetry Dashboard
figure("Name", "Rover Telemetry Dashboard", "Color", "w");
tiledlayout(4, 1, "TileSpacing", "compact", "Padding", "compact");

% Panel 1: Ultrasonic Distance
nexttile;
plot(timeSec, T.fused_dist_cm, "b-", "LineWidth", 1.5);
hold on;
yline(25, "r--", "Obstacle Threshold (25 cm)", "LineWidth", 1.2);
ylabel("Distance (cm)");
title("Kalman-Filtered Ultrasonic Range");
grid on;

% Panel 2: Ground Speed & Heading
nexttile;
yyaxis left;
plot(timeSec, T.speed_mps, "k-", "LineWidth", 1.5);
ylabel("Speed (m/s)");
yyaxis right;
plot(timeSec, T.heading_deg, "m--", "LineWidth", 1.2);
ylabel("Heading (deg)");
title("Rover Velocity & Heading");
grid on;

% Panel 3: Spectroscopy Metrics
nexttile;
yyaxis left;
plot(timeSec, T.transmittance, "g-", "LineWidth", 1.5);
ylabel("Transmittance (I/I_0)");
yyaxis right;
plot(timeSec, T.absorbance, "r-", "LineWidth", 1.5);
ylabel("Absorbance (A)");
title("Photoresistor Spectroscopy Metrics");
grid on;

% Panel 4: Fortran Motor PWM Commands
nexttile;
plot(timeSec, T.left_pwm, "b-", "LineWidth", 1.5);
hold on;
plot(timeSec, T.right_pwm, "r--", "LineWidth", 1.5);
ylabel("Motor PWM (%)");
xlabel("Mission Time (seconds)");
title("Closed-Loop Motor Commands from Fortran");
legend("Left Motor PWM", "Right Motor PWM", "Location", "best");
ylim([-105 105]);
grid on;

%% Optional: Environmental Sensors (if clean_telemetry.csv was also uploaded)
if isfile(cleanFile)
    Tc = readtable(cleanFile);
    tCleanSec = Tc.timestamp_ms / 1000.0;

    figure("Name", "Environmental Telemetry", "Color", "w");
    tiledlayout(2, 1, "TileSpacing", "compact");

    nexttile;
    plot(tCleanSec, Tc.temp_c, "r-", "LineWidth", 1.5);
    ylabel("Temperature (°C)");
    title("BMP180 Ambient Temperature");
    grid on;

    nexttile;
    plot(tCleanSec, Tc.pressure_hpa, "b-", "LineWidth", 1.5);
    ylabel("Pressure (hPa)");
    xlabel("Mission Time (seconds)");
    title("BMP180 Barometric Pressure");
    grid on;
end
