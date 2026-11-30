#ifndef GUIDE4_CONTROLLER_H
#define GUIDE4_CONTROLLER_H

#include "main.h"

typedef enum {
    STATE_IDLE,
    STATE_MOVING
} MoveState;

extern volatile MoveState currentState;

void move(int8_t cells);
void turn(int8_t quarterTurns);
void runPath(void);

#endif
