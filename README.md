# Micromouse Guide 4: maze route

The default firmware runs the 13-command maze route in [main.c](Core/Src/main.c).
Start at the first cell center facing the first forward segment.

```text
Forward 1 → Left → Forward 1 → Right → Forward 1 → Left
→ Forward 1 → Left → Forward 1 → Left → Forward 2 → Right → Forward 2 → Stop
```

The route covers nine forward cells and six quarter-turns. Each command must
settle before the next begins, with a 50 ms pause between commands.

## Get and run the code

```sh
git fetch origin
git switch --track origin/codex/guide4-straight-line
```

If that branch already exists locally, switch to it and run `git pull --ff-only`.
Open the repository folder in VS Code. On macOS and Windows, run **Build Rat**
to compile or **Flash via DFU (CubeProgrammer)** to build, program and verify the
board. Enter DFU with BOOT0 and NRST if needed.

On macOS, you can also build from the repository folder with
`bash tools/rat-macos.sh Build`. The firmware is written to
`build/macos-clang-debug/26Fall_Rat.elf`. See [START-HERE.md](START-HERE.md)
for toolchain setup and DFU commands.

- Power-up and reset leave both motors stopped.
- A short press and release of **KEY** starts the selected test.
- Press **KEY** during the route, including a pause, to cancel it.
- Turns time out after three seconds and forward moves after 3.5 seconds.
  After a timeout, a new short press starts the route from step one.
  Reposition the rat at the start first.
- If a route step faults, the Black Pill LED repeats a group of blinks.
  The number of blinks identifies the step that faulted.
- Hold **KEY** for one second to enter DFU.

## Where to edit

- [Route and pauses](Core/Src/main.c): edit `selectedRoute` and `routePauseMs`.
  A positive pivot is right and a negative pivot is left.
- [Calibration and test selection](Core/Inc/guide4_config.h): the current
  settings are **1150 counts per cell**, **852 counts per quarter-turn** and
  a **0.70 right encoder scale**. Set `GUIDE4_TEST_MODE` to choose the maze
  route, the short route, a single cell or a left-turn test.
- [PD control](Core/Src/pid.c): forward moves settle on distance and heading.
  In-place turns use heading and wheel motion to settle.
- [CubeMX project](26Fall_Rat.ioc) and [motor outputs](Core/Src/motors.c):
  on this rat, positive PWM uses PB9 / TIM4 CH4 for left and PB6 / TIM4 CH1
  for right. The left pin labels in CubeMX still use the guide's naming.
- [Guide 4 walkthrough](docs/GUIDE4-NEXT-STEPS.md): earlier calibration steps
  and separate reference examples.

Teleplot reports `routeStep` (the last step started, counting from 1),
`distanceError`, `turnError` and `turnFault` (0 none, 1 timeout, 2 out of range).

The Windows Debug build passed. Individual moves and turns were tested on the
rat, and the latest maze run mostly worked. Confirm the listed commands against
the intended maze path before relying on this sequence for competition.
