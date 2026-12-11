# SEL Protection Board: latching current limiter for latch-up

*Nour Abid, 2026. KiCad 7, 4-layer PCB, STM32 firmware in C.*

In space, a heavy ion can trigger a **Single-Event Latch-up (SEL)** in a CMOS chip: a parasitic thyristor turns on and the chip suddenly draws a large current from its supply. If the power is not removed quickly, the chip burns. If it is removed for a moment and then restored, the chip usually works again.

Satellites protect their sensitive loads with a **Latching Current Limiter (LCL)**. This board is a small, open LCL that demonstrates the principle on the bench:

1. **Measure:** a 50 mΩ shunt and an INA240 amplifier (×50, 400 kHz) give 2.5 V per amp.
2. **Detect:** a 7 ns comparator compares it with a threshold set by the MCU's DAC.
3. **Cut:** a latch and an AND gate switch the P-MOSFET off in hardware, **with no firmware in the loop** (estimated 2–5 µs).
4. **Recover:** the MCU time-stamps the event, waits 100 ms with the power off, clears the latch and powers the load again. After 3 events in 10 s it gives up: that is a permanent short, not a latch-up.
5. **Test:** an on-board **latch-up injector** (10 Ω load switched by a MOSFET) simulates an event from a push-button.

![SEL board](images/board_3d.png)

## Specifications

| Item | Value |
|---|---|
| Supply | USB-C 5 V (5.1 kΩ CC resistors), 1.5 A resettable fuse, ESD protection |
| Protected output | 5 V, up to 1.2 A, on a screw terminal (device under test) |
| Trip threshold | 20 mA … 1200 mA, set by the 12-bit DAC (about 0.3 mA steps), with about 13 mA hysteresis |
| Trip path | INA240A2 → LMV7219 → 74AUP1G74 latch → 74LVC1G11 → 2N7002 → AO3401A. Pure hardware |
| Trip time | Estimated 2–5 µs (dominated by the INA240 settling and the MOSFET gate), to be measured |
| Recovery | Automatic power-cycle after 100 ms. Lock-out after 3 events in 10 s |
| Injector | 10 Ω / 2 W load = 500 mA at 5 V, pulses of 50 ms (button or command) |
| Telemetry | USB virtual COM port (CP2102N, no driver code on the MCU), 115200 8N1 |
| MCU | STM32L431: DAC, ADC, EXTI interrupt on the latch output |
| Scope test points | ISENSE, COMP_N, GATE_P, VOUT, GND, ITHR |
| PCB | 65 × 45 mm, 4 layers (F.Cu / GND / In2 / B.Cu) |

## Design highlights

- **Hardware first:** the firmware can crash and the output is still protected. The AND gate also takes the comparator output directly, so the MOSFET starts turning off even before the latch has switched.
- **Safe by default:**
  - every control line has a pull resistor (output OFF, injector OFF, latch not cleared) until the MCU is running;
  - the firmware always disables the output *before* it clears the latch, so a glitch can never pass.
- **Real space logic:** the off-time, the retry and the lock-out after repeated events are the same rules an on-board computer applies to a payload.
- **Measurable:** every node of the fast path has a test point, so the trip time can be shown on a scope.

## Board

![PCB top view](images/board_top.png)

## Schematic

![Schematic](images/schematic.png)

## Code structure

| Folder | Content |
|---|---|
| `firmware/src/` | Application, board support and drivers (C, no HAL) |
| `firmware/include/` | Pin map and driver headers |
| `firmware/Makefile`, `*.ld` | Build with `arm-none-eabi-gcc`, linker script for the STM32L431 |

## Firmware

```bash
cd firmware
make && make flash        # arm-none-eabi-gcc + ST-LINK on J2
```

Open the USB serial port at 115200 baud:

```
status              output state, current, voltage, threshold, event count
on | off            switch the protected output
thr 300             trip threshold in mA (20 ... 1200)
inject 50           simulate a latch-up for 50 ms (also: INJECT button)
auto on | auto off  automatic power-cycle after an event
reset               clear the event counter and the lock-out
```

Example session:

```
SEL protection board v1.0 - type 'help'
output ON | I=42mA V=4980mV | threshold 300mA | events 0 | auto-restart on
injecting a simulated latch-up (10 ohm load, 50 ms)
SEL #1 at t=8214 ms: over-current > 300 mA, output cut by hardware
power-cycled after 100 ms: output ON, I=41mA
```

## Verification done

- Schematic ↔ design source: netlist compared pin by pin, **198 / 198 pins match**.
- PCB DRC (KiCad 7): **0 errors, 0 unconnected items**.
- Firmware: builds with **0 warnings** (`-Wall -Wextra`), 11 kB flash.

## Status and next steps

Revision 1.0 design is complete. **It has not been manufactured or tested yet.** The planned measurements:

- [ ] Trip time on the scope (ISENSE → GATE_P → VOUT), at 300 mA and 1 A thresholds
- [ ] Threshold accuracy (DAC setting vs measured trip current)
- [ ] Injector and automatic recovery test, lock-out test with a hard short
- [ ] Rev B: second channel (3.3 V), CAN interface, a faster gate driver if the trip time is above 5 µs

## Author

**Nour Abid**, Electronics & Embedded Systems Engineer · [LinkedIn](https://www.linkedin.com/in/abid-nour/) · [Portfolio](https://nourabid.netlify.app/)
