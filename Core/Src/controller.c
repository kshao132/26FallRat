/*
 * controller.c
 */

#include "main.h"
#include "controller.h"
#include "pid.h"

MoveState currentState = STATE_IDLE; // Set the initial state to idle

void move(int8_t n) {
	/*
	 * For Guide 4.1: Don't worry about implementing this yet
	 * For Guide 4.2: This function should set the distance and angle goals appropriately for PID (hint: using the setGoal functions in pid.c)
	 * and wait until the error becomes sufficiently small and persistent before exiting. Afterwards, set the currentState value approprpiately.
	 */
}

void turn(int8_t n) {
	/*
	 * For Guide 4.1: Don't worry about implementing this yet
	 * For Guide 4.2: This function should set the distance and angle goals appropriately for PID (hint: using the setGoal functions in pid.c)
	 * and wait until the error becomes sufficiently small and persistent before exiting. Afterwards, set the currentState value approprpiately.
	 */
}
