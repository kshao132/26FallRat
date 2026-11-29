# Micromouse: Guide 4 Part 1

This branch contains the complete current straight-line PD implementation,
based on Kevin's completed Guide 3 code. It is ready to build, but has not been
tuned or physically verified on the rat.

## What runs

- After hardware initialization, both motors are commanded at 30% PWM.
- SysTick calls the encoder-based PD update every millisecond.
- `kPw` and `kDw` are deliberately zero initially. This means equal motor PWM
  with **no steering correction yet**; it does not guarantee straight travel.
- There is no startup countdown or automatic timed stop.
- Holding the user button for one second stops control and motors, blinks the
  LED, and requests DFU mode for flashing.
- Existing Guide 3 IR and encoder Teleplot output remains present. The
  calculated PD error has not yet been added to Teleplot.

## Windows build

Open this repository folder in VS Code and use the existing build task, or:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/rat.ps1 -Action Build
```

The project uses the existing Windows STM32Cube GCC setup. Open
`26Fall_Rat.ioc` in CubeMX to inspect the saved hardware configuration.
No additional CubeMX peripheral configuration is needed for Guide 4.
Installed tools and USB drivers are not supplied by Git.

## Code and next steps

- `Core/Src/pid.c`: current Part 1 controller and untuned constants.
- `Core/Src/systick.c`: millisecond update and Part 1 counter overflow handling.
- `Core/Src/stm32f4xx_it.c`: interrupt connection.
- `Core/Src/main.c`: startup enable and stop-before-DFU behavior.
- `Core/Src/controller.c`: Part 2 move/turn stubs, intentionally unfinished.
- [Guide 4 remaining programming instructions](docs/GUIDE4-NEXT-STEPS.md).
- [Separate Part 2 example files](docs/guide4-part2-examples/START-HERE.txt).

The examples are excluded from the firmware source list. They are reference
replacements for later work, not active Part 2 functionality.

Historical `GUIDE1-CHANGES.md` and `GUIDE2-PROGRESS.md` describe earlier stages;
their unfinished-work notes are not the status of this Guide 4 branch.
