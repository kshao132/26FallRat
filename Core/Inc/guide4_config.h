#ifndef GUIDE4_CONFIG_H
#define GUIDE4_CONFIG_H

/* Select the test a short KEY press starts. */
#define GUIDE4_TEST_ONE_CELL    1
#define GUIDE4_TEST_LEFT_TURN   2
#define GUIDE4_TEST_SHORT_ROUTE 3
#define GUIDE4_TEST_MAZE_ROUTE  4
#ifndef GUIDE4_TEST_MODE
#define GUIDE4_TEST_MODE GUIDE4_TEST_MAZE_ROUTE
#endif

/* Measure these on YOUR rat. Zero means not measured; commands are rejected. */
#define COUNTS_PER_CELL       1150.0f
/* Convert raw right counts to left-equivalent counts before comparing wheels. */
#define RIGHT_ENCODER_SCALE 0.70f
/* Part 1 straight-line video settings, kept here for reference:
 * For 3000 ms, error = 0.70f * rightCount - leftCount.
 * P gain = 0.0010f, D gain = 0.0f. Limit correction to +/-0.10f.
 * Left PWM = 0.32f + correction. Right PWM = 0.32f - correction.
 * Part 2 instead computes forward PWM from the remaining distance. */
/* Hand-turned clockwise: left = +445, right = -438.
 * Angle = 445 - 0.70 * (-438) = 751.6 left-equivalent counts.
 was too small so added 10degrees more roughly - 846*/
#define COUNTS_PER_90_DEGREES 852.0f

/* Copy your tuned Part 1 angle gains, then tune the Part 2 distance gains.
 * D gains multiply error change per 1 ms update, not change per second. */
#define KP_ANGLE    0.0010f
#define KD_ANGLE    0.0f
#define KP_DISTANCE 0.0020f
#define KD_DISTANCE 0.0f

/* Illustrative settings only; these also need hardware verification. */
#define MAX_DISTANCE_PWM 0.32f
/* Keep enough drive to roll near the target, then cut forward drive. */
#define MIN_DISTANCE_PWM 0.26f
#define MAX_ANGLE_PWM    0.10f
/* The rat timed out with 456 counts remaining at 30% during a pivot. */
#define MAX_PIVOT_PWM    0.40f
/* The faster pivot stalled and hummed once its command fell to about 21%. */
#define MIN_PIVOT_PWM    0.30f
#define DISTANCE_TOLERANCE_COUNTS 10.0f
#define ANGLE_TOLERANCE_COUNTS   10.0f
/* A straight segment can finish within about 2 degrees of its starting heading. */
#define MOVE_ANGLE_TOLERANCE_COUNTS 20.0f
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
/* Stop a stuck command. A fresh KEY press can acknowledge a timeout. */
#define COMMAND_TIMEOUT_MS 3000U
/* Give the longer cell calibration extra time to settle during a move. */
#define MOVE_TIMEOUT_MS 3500U

#endif
