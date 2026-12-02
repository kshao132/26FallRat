#ifndef GUIDE4_PID_H
#define GUIDE4_PID_H

#include "main.h"

extern volatile uint8_t pidEnabled;
typedef enum {
    PID_FAULT_NONE = 0,
    PID_FAULT_TIMEOUT = 1,
    PID_FAULT_RANGE = 2
} PIDFault;

extern volatile PIDFault pidFault;
extern volatile float pidDistanceError;
extern volatile float pidAngleError;

void resetPID(void);
void stopPID(void);
void updatePID(void);
void setPIDGoalD(int16_t distance);
void setPIDGoalA(int16_t angle);
void PIDdone(void);

#endif
