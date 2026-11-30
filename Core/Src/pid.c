/*
 * pid.c
 */

#include "main.h"
#include "pid.h"
#include "motors.h"
#include "encoders.h"

// Start at 0
static const float kPw = 0.0f;
static const float kDw = 0.0f;

// Example test settings, need to be tuned
static const float forwardPWM = 0.30f;
static const float maxCorrection = 0.15f;

/* Main enables control after hardware initialization. */
volatile uint8_t pidEnabled = 0;

void resetPID() {
	/*
	 * For Guide 4.1: This function does not need to do anything
	 * For Guide 4.2: This function should reset all the variables you define in this file to help with PID to their default
	 * values. You should also reset your motors and encoder counts (if you tell your rat to turn 90 degrees, there will be a big
	 * difference in encoder counts after it turns. If you follow that by telling your rat to drive straight without first
	 * resetting the encoder counts, your rat is going to see a huge angle error and be very unhappy).
	 *
	 * You should additionally set your distance and error goal values (and your oldDistanceError and oldAngleError) to zero.
	 */
}

void updatePID() {
	/*
	 * This function will do the heavy lifting PID logic. It should do the following: read the encoder counts to determine an error,
	 * use that error along with some PD constants you determine in order to determine how to set the motor speeds, and then actually
	 * set the motor speeds.
	 *
	 * For Guide 4.1: implement this function to get your rat to drive forwards indefinitely in a straight line. Refer to pseudocode
	 * example document on the google drive for some pointers
	 *
	 * TIPS (Guide 4.1): Create kPw and kDw variables, and use a variable to store the previous error for use in computing your
	 * derivative term. You may get better performance by having your kDw term average the previous handful of error values instead of the
	 * immediately previous one, or using a stored error from 10-15 cycles ago (stored in an array?). This is because systick calls so frequently
	 * that the error change may be very small and hard to operate on.
	 *
	 * For Guide 4.2: implement this function so it calculates distanceError as the difference between your goal distance and the average of
	 * your left and right encoder counts. Calculate angleError as the difference between your goal angle and the difference between your left and
	 * right encoder counts. Refer to pseudocode example document on the google drive for some pointers.
	 */

	 static int32_t previousError = 0;
	 static uint8_t havePreviousError = 0;

	 if (!pidEnabled) {
		previousError = 0;
		havePreviousError = 0;
		return;
	 }

	  /* Read the current counts directly from the encoder functions. */
    int32_t leftCount = getLeftEncoderCounts();
    int32_t rightCount = getRightEncoderCounts();

    /* Positive error means the right wheel has travelled farther. */
    int32_t error = rightCount - leftCount;

	 /* Avoid a derivative jump on the first update. */
    int32_t errorChange = 0;
    if (havePreviousError) {
        errorChange = error - previousError;
    }

    float correction =
        kPw * (float)error +
        kDw * (float)errorChange;

	 /* Keep the correction within our chosen bounds. */
    if (correction > maxCorrection) {
        correction = maxCorrection;
    } else if (correction < -maxCorrection) {
        correction = -maxCorrection;
    }

	/* Help the wheel that is behind and slow the one ahead. */
    setMotorLPWM(forwardPWM + correction);
    setMotorRPWM(forwardPWM - correction);

    previousError = error;
    havePreviousError = 1;

}

void setPIDGoalD(int16_t distance) {
	/*
	 * For Guide 4.1: this function does not need to do anything.
	 * For Guide 4.2: this function should set a variable that stores the goal distance.
	 */
}

void setPIDGoalA(int16_t angle) {
	/*
	 * For Guide 4.1: this function does not need to do anything
	 * For Guide 4.2: This function should set a variable that stores the goal angle.
	 */
}

void PIDdone(void) {
	/*
	 * For Guide 4.1: this function does not need to do anything (your rat should just drive straight indefinitely)
	 * For Guide 4.2: this function should set the currentState to STATE_IDLE if the Rat has achieved the set goal. One way to do this by having updatePID() set some variable when
	 * the error is zero (realistically, have it set the variable when the error is close to zero, not just exactly zero). You will have better results if you make
	 * PIDdone() return true only if the error has been sufficiently close to zero for a certain number, say, 50, of SysTick calls in a row.
	 */
}
