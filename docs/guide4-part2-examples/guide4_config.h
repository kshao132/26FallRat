#ifndef GUIDE4_CONFIG_H
#define GUIDE4_CONFIG_H

/* Measure these on YOUR rat. Zero means not measured; commands are rejected. */
#define COUNTS_PER_CELL       0.0f
#define COUNTS_PER_90_DEGREES 0.0f

/* Copy your tuned Part 1 angle gains, then tune the Part 2 distance gains.
 * D gains multiply error change per 1 ms update, not change per second. */
#define KP_ANGLE    0.0f
#define KD_ANGLE    0.0f
#define KP_DISTANCE 0.0f
#define KD_DISTANCE 0.0f

/* Illustrative settings only; these also need hardware verification. */
#define MAX_DISTANCE_PWM 0.30f
#define MAX_ANGLE_PWM    0.15f
#define DISTANCE_TOLERANCE_COUNTS 10.0f
#define ANGLE_TOLERANCE_COUNTS   10.0f
#define SETTLED_COUNTS_PER_TICK    1.0f
#define SETTLED_TICKS             50U

/* Optional acceleration/deceleration limiting: 0 disables it.
 * Example for later testing: 0.001f limits PWM change to 0.001 each ms.
 * This limits commanded PWM change; it does not measure acceleration. */
#define PWM_CHANGE_PER_TICK 0.0f

/* No counter rebasing in this Part 2 example: stop before 16-bit wrap.
 * Split long routes into shorter individual moves. */
#define MAX_COMMAND_COUNTS 28000.0f
#define ENCODER_STOP_COUNT 30000

#endif
