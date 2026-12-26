module rover_math
    use, intrinsic :: iso_c_binding
    implicit none

    ! --- Physical & Rover Constants (Adjust to match your chassis) ---
    real(c_float), parameter  :: WHEEL_RADIUS_M   = 0.0325_c_float  ! 65mm diameter SunFounder wheel
    integer(c_int), parameter :: TICKS_PER_REV    = 20              ! Encoder pulses per full wheel turn
    real(c_float), parameter  :: PI               = 3.14159265_c_float
    real(c_float), parameter  :: METERS_PER_TICK  = (2.0_c_float * PI * WHEEL_RADIUS_M) / real(TICKS_PER_REV, c_float)
    real(c_float), parameter  :: SEA_LEVEL_HPA    = 1013.25_c_float
    real(c_float), parameter  :: TURN_RATE_RAD_S  = 1.25_c_float    ! Angular turn velocity when pivoting (rad/s)

    ! --- Persistent Internal State Across Steps ---
    logical        :: is_initialized    = .false.
    integer(c_int) :: prev_timestamp_ms = 0
    integer(c_int) :: prev_ticks        = 0
    real(c_float)  :: base_altitude_m   = 0.0_c_float
    real(c_float)  :: ref_intensity_i0  = 0.0_c_float

    ! Dead-reckoning pose & filtered telemetry
    real(c_float)  :: pos_x_m           = 0.0_c_float
    real(c_float)  :: pos_y_m           = 0.0_c_float
    real(c_float)  :: heading_rad       = 0.0_c_float
    real(c_float)  :: fused_dist_cm     = 400.0_c_float
    real(c_float)  :: fused_alt_m       = 0.0_c_float

contains

    ! Reset internal state if a new telemetry run starts
    subroutine reset_rover_state() bind(C, name="reset_rover_state")
        is_initialized    = .false.
        prev_timestamp_ms = 0
        prev_ticks        = 0
        base_altitude_m   = 0.0_c_float
        ref_intensity_i0  = 0.0_c_float
        pos_x_m           = 0.0_c_float
        pos_y_m           = 0.0_c_float
        heading_rad       = 0.0_c_float
        fused_dist_cm     = 400.0_c_float
        fused_alt_m       = 0.0_c_float
    end subroutine reset_rover_state

    ! Main physics, sensor fusion, spectroscopy, odometry, and motor control step
    subroutine compute_rover_step( &
            timestamp_ms, dist_cm, temp_c, press_hpa, ticks, photo_raw, &
            rain, wet, vib, &
            left_pwm, right_pwm, out_x, out_y, out_z, out_heading_deg, out_speed_mps, &
            out_fused_dist, out_transmittance, out_absorbance &
            ) bind(C, name="compute_rover_step")

        ! Inputs from Python
        integer(c_int), value  :: timestamp_ms, ticks
        real(c_float), value   :: dist_cm, temp_c, press_hpa, photo_raw
        logical(c_bool), value :: rain, wet, vib

        ! Outputs back to Python (for motors & ParaView)
        real(c_float), intent(out) :: left_pwm, right_pwm
        real(c_float), intent(out) :: out_x, out_y, out_z
        real(c_float), intent(out) :: out_heading_deg, out_speed_mps
        real(c_float), intent(out) :: out_fused_dist, out_transmittance, out_absorbance

        ! Local calculation variables
        real(c_float)  :: dt_sec, delta_dist_m, raw_alt_m, speed_scale
        integer(c_int) :: delta_ticks

        ! 1. Hypsometric Barometric Altitude Equation (BMP180)
        if (press_hpa > 0.0_c_float) then
            raw_alt_m = 44330.0_c_float * (1.0_c_float - (press_hpa / SEA_LEVEL_HPA)**(1.0_c_float / 5.255_c_float))
        else
            raw_alt_m = 0.0_c_float
        end if

        ! Initialize baseline on first sample
        if (.not. is_initialized) then
            prev_timestamp_ms = timestamp_ms
            prev_ticks        = ticks
            base_altitude_m   = raw_alt_m
            fused_alt_m       = 0.0_c_float
            fused_dist_cm     = dist_cm
            ref_intensity_i0  = max(photo_raw, 1.0_c_float)
            is_initialized    = .true.
        end if

        ! 2. Time Step (dt in seconds)
        dt_sec = real(timestamp_ms - prev_timestamp_ms, c_float) / 1000.0_c_float
        if (dt_sec <= 0.0_c_float) dt_sec = 0.05_c_float
        prev_timestamp_ms = timestamp_ms

        ! 3. Complementary / Exponential Sensor Fusion Filters
        fused_dist_cm  = (0.65_c_float * dist_cm) + (0.35_c_float * fused_dist_cm)
        fused_alt_m    = (0.20_c_float * (raw_alt_m - base_altitude_m)) + (0.80_c_float * fused_alt_m)
        out_fused_dist = fused_dist_cm

        ! 4. Spectroscopy Calculation (Transmittance & Beer-Lambert Absorbance)
        out_transmittance = max(photo_raw, 0.01_c_float) / ref_intensity_i0
        out_absorbance    = -log10(max(out_transmittance, 0.0001_c_float))

        ! 5. Wheel Odometry & Linear Velocity (m/s)
        delta_ticks   = ticks - prev_ticks
        prev_ticks    = ticks
        delta_dist_m  = real(delta_ticks, c_float) * METERS_PER_TICK
        out_speed_mps = delta_dist_m / dt_sec

        ! 6. Proportional Navigation & Safety Control Law
        if (rain .or. wet) then
            ! Immediate halt to protect electronics
            left_pwm  = 0.0_c_float
            right_pwm = 0.0_c_float
        else if (vib) then
            ! Impact recovery: reverse slowly
            left_pwm  = -45.0_c_float
            right_pwm = -45.0_c_float
        else if (fused_dist_cm < 25.0_c_float) then
            ! Close obstacle: pivot right and update heading angle
            left_pwm    = 60.0_c_float
            right_pwm   = -60.0_c_float
            heading_rad = heading_rad - (TURN_RATE_RAD_S * dt_sec)
        else if (fused_dist_cm < 60.0_c_float) then
            ! Approaching obstacle: smoothly scale speed between 35% and 75%
            speed_scale = 35.0_c_float + ((fused_dist_cm - 25.0_c_float) / 35.0_c_float) * 40.0_c_float
            left_pwm    = speed_scale
            right_pwm   = speed_scale
        else
            ! Open terrain: cruise speed
            left_pwm  = 75.0_c_float
            right_pwm = 75.0_c_float
        end if

        ! Wrap heading angle to [-PI, PI]
        heading_rad = atan2(sin(heading_rad), cos(heading_rad))

        ! 7. 2D Dead-Reckoning Kinematics (X, Y Position)
        pos_x_m = pos_x_m + delta_dist_m * cos(heading_rad)
        pos_y_m = pos_y_m + delta_dist_m * sin(heading_rad)

        ! 8. Populate Output Arguments
        out_x           = pos_x_m
        out_y           = pos_y_m
        out_z           = fused_alt_m
        out_heading_deg = heading_rad * (180.0_c_float / PI)

    end subroutine compute_rover_step

end module rover_math
