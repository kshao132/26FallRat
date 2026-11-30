#include "controller.h"
#include "pid.h"
#include "guide4_config.h"

volatile MoveState currentState = STATE_IDLE;

/* Nonblocking: each function starts ONE command, then returns to main.
 * SysTick executes the command; PIDdone later recognizes completion. */
void move(int8_t cells)
{
    if (currentState != STATE_IDLE || pidFault || cells == 0) return;
    if (COUNTS_PER_CELL <= 0.0f) return; /* Not calibrated. */

    float target = (float)cells * COUNTS_PER_CELL;
    if (target > MAX_COMMAND_COUNTS || target < -MAX_COMMAND_COUNTS) {
        pidFault = 1;
        return;
    }
    resetPID();
    setPIDGoalD((int16_t)target);
    setPIDGoalA(0);
    currentState = STATE_MOVING;
    pidEnabled = 1;
}

void turn(int8_t quarterTurns)
{
    if (currentState != STATE_IDLE || pidFault || quarterTurns == 0) return;
    if (COUNTS_PER_90_DEGREES <= 0.0f) return; /* Not calibrated. */

    float target = (float)quarterTurns * COUNTS_PER_90_DEGREES;
    if (target > MAX_COMMAND_COUNTS || target < -MAX_COMMAND_COUNTS) {
        pidFault = 1;
        return;
    }
    resetPID();
    setPIDGoalD(0);
    setPIDGoalA((int16_t)target);
    currentState = STATE_MOVING;
    pidEnabled = 1;
}

/* Example route: six cells, two opposite signed quarter-turns.
 * Check that this route fits the actual maze. Positive turn direction must
 * be verified on your rat. The route runs once after reset, not forever. */
void runPath(void)
{
    static uint8_t step = 0;
    if (currentState != STATE_IDLE || pidFault) return;

    switch (step) {
    case 0: move(2); break;
    case 1: turn(1); break;
    case 2: move(2); break;
    case 3: turn(-1); break;
    case 4: move(2); break;
    default: return;
    }
    /* Do not advance if a command was rejected (e.g. missing calibration). */
    if (currentState == STATE_MOVING) ++step;
}
