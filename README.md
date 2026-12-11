# SEL protection board: latching current limiter

*Personal project by Nour Abid · KiCad · 4-layer PCB · Analog design · STM32 · Space*

Protects a load against single-event latch-up caused by radiation. A fast current-sense amplifier, a comparator and a hardware latch cut the power within microseconds with no firmware in the loop. The STM32 then logs the event and power-cycles the load. A push-button latch-up injector is included for demonstrations.

![3D view](images/board_3d.png)

## Board

![PCB](images/board_top.png)

## Schematic

![Schematic](images/schematic.png)

## Code

`firmware/` STM32L431 firmware in C.
