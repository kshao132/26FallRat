/* Part 2 reference: replace the Part 1 module only when ready.
 * Requires forward-positive encoder readings and forward-positive motor PWM.
 * No gains or calibration values in this example have been hardware tested. */
#include "pid.h"
#include "controller.h"
#include "guide4_config.h"
#include "encoders.h"
#include "motors.h"

volatile uint8_t pidEnabled = 0;
volatile uint8_t pidFault = 0;
volatile float pidDistanceError = 0.0f;
volatile float pidAngleError = 0.0f;

static float distanceGoal = 0.0f;
static float angleGoal = 0.0f;
static float oldDistanceError = 0.0f;
static float oldAngleError = 0.0f;
static float oldLeftPWM = 0.0f;
static float oldRightPWM = 0.0f;
static int32_t oldLeftCount = 0;
static int32_t oldRightCount = 0;
static uint8_t havePreviousSample = 0;
static volatile uint32_t settledTicks = 0;

static float magnitude(float value)
{
    return value < 0.0f ? -value : value;
}

static float clamp(float value, float maximum)
{
    if (value > maximum) return maximum;
    if (value < -maximum) return -maximum;
    return value;
}

static float rampPWM(float target, float previous)
{
    if (PWM_CHANGE_PER_TICK <= 0.0f) return target;
    return previous + clamp(target - previous, PWM_CHANGE_PER_TICK);
}

/* Call from main, after encoder/PWM initialization, or between movements. */
void resetPID(void)
{
    uint32_t savedMask = __get_PRIMASK();
    __disable_irq();
    pidEnabled = 0;
    resetMotors();
    resetEncoders();
    distanceGoal = 0.0f;
    angleGoal = 0.0f;
    oldDistanceError = 0.0f;
    oldAngleError = 0.0f;
    pidDistanceError = 0.0f;
    pidAngleError = 0.0f;
    oldLeftPWM = 0.0f;
    oldRightPWM = 0.0f;
    oldLeftCount = 0;
    oldRightCount = 0;
    havePreviousSample = 0;
    settledTicks = 0;
    pidFault = 0;
    currentState = STATE_IDLE;
    __set_PRIMASK(savedMask);
}

/* An immediate stop bypasses the optional PWM ramp. */
void stopPID(void)
{
    uint32_t savedMask = __get_PRIMASK();
    __disable_irq();
    pidEnabled = 0;
    resetMotors();
    oldLeftPWM = 0.0f;
    oldRightPWM = 0.0f;
    settledTicks = 0;
    currentState = STATE_IDLE;
    __set_PRIMASK(savedMask);
}

/* Set goals while pidEnabled is zero, before starting a command. */
void setPIDGoalD(int16_t distance)
{
    distanceGoal = (float)distance;
}

void setPIDGoalA(int16_t angle)
{
    angleGoal = (float)angle;
}

/* Called once per millisecond from SysTick. No delays or USB calls here. */
void updatePID(void)
{
    if (!pidEnabled || currentState != STATE_MOVING) return;

    int32_t left = getLeftEncoderCounts();
    int32_t right = getRightEncoderCounts();
    if (left >= ENCODER_STOP_COUNT || left <= -ENCODER_STOP_COUNT ||
        right >= ENCODER_STOP_COUNT || right <= -ENCODER_STOP_COUNT) {
        stopPID();
        pidFault = 1;
        return;
    }

    float distance = 0.5f * (float)(left + right);
    float angle = (float)(left - right);
    float distanceError = distanceGoal - distance;
    float angleError = angleGoal - angle;

    float distanceChange = 0.0f;
    float angleChange = 0.0f;
    if (havePreviousSample) {
        distanceChange = distanceError - oldDistanceError;
        angleChange = angleError - oldAngleError;
    }

    float distanceCorrection = clamp(
        KP_DISTANCE * distanceError + KD_DISTANCE * distanceChange,
        MAX_DISTANCE_PWM);
    float angleCorrection = clamp(
        KP_ANGLE * angleError + KD_ANGLE * angleChange,
        MAX_ANGLE_PWM);

    float leftTarget = limitPWM(distanceCorrection + angleCorrection);
    float rightTarget = limitPWM(distanceCorrection - angleCorrection);
    float leftPWM = rampPWM(leftTarget, oldLeftPWM);
    float rightPWM = rampPWM(rightTarget, oldRightPWM);
    setMotorLPWM(leftPWM);
    setMotorRPWM(rightPWM);

    /* Require small position errors AND small wheel movement for a sustained
     * period. Passing through the target at speed must not finish the move. */
    uint8_t closeAndSlow = havePreviousSample &&
        magnitude(distanceError) <= DISTANCE_TOLERANCE_COUNTS &&
        magnitude(angleError) <= ANGLE_TOLERANCE_COUNTS &&
        magnitude((float)(left - oldLeftCount)) <= SETTLED_COUNTS_PER_TICK &&
        magnitude((float)(right - oldRightCount)) <= SETTLED_COUNTS_PER_TICK;
    if (closeAndSlow) {
        if (settledTicks < SETTLED_TICKS) ++settledTicks;
    } else {
        settledTicks = 0;
    }

    pidDistanceError = distanceError;
    pidAngleError = angleError;
    oldDistanceError = distanceError;
    oldAngleError = angleError;
    oldLeftCount = left;
    oldRightCount = right;
    oldLeftPWM = leftPWM;
    oldRightPWM = rightPWM;
    havePreviousSample = 1;
}

/* Called repeatedly from main. Completion is measured in SysTick updates. */
void PIDdone(void)
{
    uint32_t savedMask = __get_PRIMASK();
    __disable_irq();
    if (pidEnabled && currentState == STATE_MOVING &&
        settledTicks >= SETTLED_TICKS) {
        stopPID();
    }
    __set_PRIMASK(savedMask);
}
