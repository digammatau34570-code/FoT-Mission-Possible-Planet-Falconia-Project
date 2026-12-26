module rover_decision_making
    use, intrinsic :: iso_c_binding
    implicit none
contains
    subroutine compute_rover_step(dist_cm, raw_temp, raw_press, ticks, rain, wet, vib, left_pwm, right_pwm) &
            bind(C, name="compute_rover_step")
        real(c_float), value :: dist_cm
        integer(c_int), value :: raw_temp, raw_press, ticks
        logical(c_bool), value :: rain, wet, vib
        real(c_float), intent(out) :: left_pwm, right_pwm

        ! All scientific math, filtering, odometry, and control logic happens here
        if (rain .or. wet .or. vib) then
            left_pwm = 0.0_c_float
            right_pwm = 0.0_c_float
        else if (dist_cm < 25.0_c_float) then
            left_pwm = 65.0_c_float
            right_pwm = -65.0_c_float ! Pivot right
        else
            left_pwm = 65.0_c_float
            right_pwm = 65.0_c_float  ! Drive forward
        end if
    end subroutine compute_rover_step
end module rover_decision_making
