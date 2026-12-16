# Non-blocking Timer Demo (Arduino Uno)

A small embedded-systems exercise showing how to run two periodic tasks at different rates without using `delay()`.

## What it does

- LED on **D8** changes state every **100 ms**.
- LED on **D7** changes state every **500 ms**.
- **Timer1** runs in CTC mode and generates a compare-match interrupt every **1 ms**.
- The interrupt only increments a millisecond counter. The main `loop()` checks that counter and updates the LEDs when their individual deadlines are reached.

## Hardware

- Arduino Uno (ATmega328P, 16 MHz)
- 2 LEDs
- 2 current-limiting resistors (220–330 ohms)
- Jumper wires

### Wiring

For each LED:

1. Connect Arduino **D8** (fast LED) or **D7** (slow LED) to the LED anode through a 220–330 ohm resistor.
2. Connect the LED cathode to **GND**.

## How to run

1. Open `nonblocking_timer_demo.ino` in the Arduino IDE.
2. Select **Arduino Uno** under **Tools → Board**.
3. Select the correct serial port under **Tools → Port**.
4. Click **Upload**.
5. Observe the two LEDs changing state at visibly different rates.

No external libraries are required. The sketch uses the AVR headers included with the Arduino Uno core.

## Why this is non-blocking

A `delay()` call suspends normal execution of `loop()` for the requested time. That makes it harder to service other periodic work at the right moment.

This version uses a hardware timer interrupt as a time base instead:

1. Timer1 generates a 1 ms tick.
2. The ISR increments `systemTicksMs` and immediately exits. It does not perform LED work, print to Serial, or wait.
3. `loop()` takes an atomic snapshot of the tick counter and independently checks each LED's elapsed time.
4. Each task updates its own last-run timestamp. Advancing timestamps by whole intervals avoids accumulating loop-execution drift.

The shared 32-bit counter is copied inside `ATOMIC_BLOCK` because the Uno's 8-bit processor cannot read a 32-bit value in one indivisible operation. Unsigned elapsed-time subtraction also makes the interval checks safe when the counter wraps around.

## Design notes and limitations

- The example is written for a standard **16 MHz Arduino Uno / ATmega328P**.
- Timer1 is dedicated to this scheduler. Libraries such as `Servo` or `TimerOne` that also use Timer1 may conflict with it. Timer1 also controls PWM on pins D9 and D10, so those PWM functions should not be used alongside this sketch.
- Keep interrupt handlers short. Put application work in `loop()`, not in the ISR.
- The two intervals are toggle intervals, not complete blink-cycle periods. D8 completes an on/off cycle every 200 ms; D7 completes one every 1000 ms.
