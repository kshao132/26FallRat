#include "systick.h"
#include "pid.h"

void SysTickFunction(void)
{
    updatePID();
}

/* Do NOT retain the Part 1 encoder-reset block with this Part 2 example.
 * Resetting counts mid-move loses the distance already travelled. This
 * example bounds command lengths and stops before counter wrap instead. */
