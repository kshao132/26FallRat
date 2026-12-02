# Guide 4: from straight-line control to a fixed route

For the integrated maze route and current controls, start with the
[repository README](../README.md). The sections below document the earlier
calibration and implementation walkthrough.

This describes the remaining programming from **Micromouse 2026-2027 Guide 4:
Driving with PID**, Parts 1 and 2. It follows the guide's tasks, while the
attached example code uses explicitly documented implementation choices.
The local PDF is not included in this repository.

## 1. Get this branch

Commit or otherwise preserve your own work before changing branches:

```sh
git fetch origin
git switch --track origin/codex/guide4-straight-line
```

If that local branch already exists, switch to it and use `git pull --ff-only`.
Open the repository folder in VS Code. The complete current CubeMX settings
are in `26Fall_Rat.ioc`. Windows tasks use `tools/rat.ps1`; the inherited Mac
task overrides are also retained. Build results reported here cover Windows
GCC, not a separately verified Mac build.

## 2. Finish Part 1 on the rat

The software connections and PD arithmetic are implemented. Real tuning is
still required:

1. Verify a positive PWM command drives each wheel forward. Test separately.
2. Verify each encoder count increases when its wheel rolls forward. If not,
   normalize that accessor's sign in `encoders.c`. Review the counter-rebasing
   write in `systick.c` too: it must convert normalized counts back to the raw
   right-timer direction if the right accessor is negated.
3. `pid.c` starts with `forwardPWM = 0.25f`, `maxCorrection = 0.10f`, and both
   angle gains zero. These are initial settings, not tested motor speeds.
4. Gradually tune `kPw` first, then `kDw`, as Part 1 Step 3 describes. These D
   gains multiply error change per 1 ms update, not change per second.
5. Add PD error telemetry from the controller to the existing main-loop USB
   output. Do not put USB output or delays inside the SysTick control update.
6. Demonstrate straight travel beside a reference object and record the gains.

Current equations, assuming forward-positive encoder and motor conventions:

```text
error = right - left
correction = kPw * error + kDw * (error - previousError)
leftPWM = forwardPWM + correction
rightPWM = forwardPWM - correction
```

The correction is bounded. Previous error persists between updates, and the
first derivative sample is suppressed. This matches wheel travel; wheel slip
or unequal wheel diameters can still affect the physical path.

## 3. Add the Part 2 controller state (Step 1)

Replace constant forward drive with distance and angle targets. In `pid.c`,
track target distance, target angle, previous errors, and completion history.

```text
currentDistance = (left + right) / 2
currentAngle = left - right
distanceError = distanceGoal - currentDistance
angleError = angleGoal - currentAngle
```

Distance and angle are measured in encoder units, not centimeters/degrees.
Use a wide type or float for sums/differences; do not store the difference of
two signed 16-bit readings in a signed 16-bit variable.

Implement `setPIDGoalD`, `setPIDGoalA`, `resetPID`, and revise `updatePID`.
Reset motor output, encoder counts, goals, previous errors and completion
tracking between commands. Initialize/reset only after hardware setup.

Calculate separate distance and angle PD corrections. With the definitions
above, left output is distanceCorrection + angleCorrection and right output
is distanceCorrection - angleCorrection. Bound both corrections separately.
Power limits and gain values are tuning choices, not universal constants.

## 4. Detect completion and schedule commands (Step 2)

Use `STATE_MOVING` while a command runs and `STATE_IDLE` when ready for another.
Measure sustained near-target behavior in the millisecond update. `PIDdone()`
is called repeatedly from the main loop and stops the motors/sets idle once
completion is confirmed.

The guide/template suggest multiple consecutive close-enough samples rather
than exact equality. The example uses 50 ms, sample tolerances, and a low
wheel-motion condition. These are example choices requiring verification.

The reference `move` and `turn` functions are nonblocking: start a command and
return. Do not combine that approach with a main-loop blocking wait which
prevents `PIDdone()` from being called.

## 5. Measure and implement turning (Step 3)

1. Disable motor output and reset counts before measurement.
2. Roll the entire rat through 90 degrees without wheel slip.
3. Record the magnitude of left count minus right count. Repeating several
   quarter-turns and averaging can improve the measurement.
4. Store that value as counts per quarter-turn.
5. Implement `turn(n)`: reset the previous command, set distance goal to zero,
   set angle goal to n times that measurement, and start control.
6. Test one `turn(1)`, then the opposite direction. Verify which physical
   direction a positive target produces. Restore motor output for these tests.

## 6. Measure and implement fixed-distance movement (Step 4)

1. With motor output disabled and counts zeroed, roll from one cell center to
   the next. Record the average of the left and right readings.
2. Store that as counts per cell.
3. Implement `move(n)`: reset, set angle goal to zero, set distance goal to n
   times counts per cell, then start control.
4. Test one `move(1)` and tune distance gains while checking straightness and
   stopping. Tolerances and correction limits also need adjustment on hardware.

Do not preserve Part 1's mid-run encoder reset in Part 2: it would discard
travel already counted toward the distance goal. The example instead limits
individual command lengths and stops before counter wrap. A different design
could maintain accumulated encoder totals, but that is not implemented here.

## 7. Optional acceleration smoothing (Step 5)

The example's `PWM_CHANGE_PER_TICK` defaults to zero (disabled). A positive
value limits commanded PWM change per millisecond. This also changes
deceleration and tuning; immediate stop bypasses the ramp. It is a command
ramp, not a measurement of physical acceleration. Finish the required moves
before tuning this optional feature.

## 8. Follow a fixed path (Step 6)

Keep a route index in a main-loop function. Issue exactly one new command
when idle, then advance the index. Stop issuing commands after the final step.
The reference route is move(2), turn(1), move(2), turn(-1), move(2): six cells
and two turns. Confirm it fits the actual maze and your turn sign convention.

```c
/* In the main loop, in addition to existing Teleplot and DFU handling: */
PIDdone();
runPath();
```

For individual tests, call either `move(1)` or `turn(1)` once after
initialization, then call only `PIDdone()` in the loop. Do not also run the
route, or put a single-test command directly in the repeating loop.

## 9. Use the examples as coordinated replacements

[Start with the integration notes](guide4-part2-examples/START-HERE.txt).
The files are intentionally outside `Core` and not listed in CMake.

- `pid.c`/`pid.h`: Part 2 PD, reset/stop, goal setters, completion detection.
- `controller.c`/`controller.h`: commands, shared state and route index.
- `systick.c`: Part 2 update without Part 1 counter rebasing.
- `guide4_config.h`: calibration, gains, correction limits and optional ramp.

When ready, replace corresponding active files rather than adding duplicates.
Keep the existing `systick.h`. Copy `guide4_config.h` into `Core/Inc`.
Part 1 now waits for KEY and uses `startStraightTest()` with a three-second
deadline. When adopting Part 2, replace the button event's startStraightTest
call with your chosen command/route arming logic and remove the Part 1 timed
test module. Keep `resetPID()` after hardware setup. Commands now enable
control themselves. Use `stopPID()` before DFU
blinking. No new CubeMX configuration is required for these functions.

The calibration defaults are zero, so example commands reject moves until
measurements are entered. All gains are zero until tuned. The example modules
were separately compiled and combined with Windows GCC; a full application
integration and physical tests have not been performed. They do not implement
a stalled-motor timeout, IR wall steering, or automatic maze solving.

## 10. Checkoff and validation

The guide asks for a straight-line demonstration and a chosen maze path with
at least six cells and two turns. Acceleration smoothing is optional.

The active Part 1 firmware builds with the Windows Debug GCC task. No rat was
available for direction, movement, gain, tolerance or calibration verification.
A successful build does not establish that the rat drives straight or that
Guide 4 is complete.
