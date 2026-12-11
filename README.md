# i2c_hanger
This repo contains firmware for a Teensy 4x to intentionally cause an I2C bus hang. This is used to test bus recovery logic on a target system.

## Theory of operation
The program monitors the I2C lines and resets the target processor mid-transfer, in order to leave any I2C peripherals in a busy state.
If the target does not properly perform I2C bus recovery, all subsequent I2C transations will fail. If it does perform recovery correctly,
at most one transaction at the start will fail, but all others will succeed.

An interrupt handler is called on the falling edge of SDA. Each pulse is counted. If SDA falls while SCL is high, that indicates a
START transaction on the I2C bus.

Another interrupt handler is called on the rising edge of SCL. Each SCL pulse is counted. If a hang event was requested, it checks
if the desired number of pulses have occurred. If so, it asserts the /RST line low and turns on the LED.

The two interrupt handlers work together. Before the SCL handler begins counting SCL pulses before hanging the bus, the SDA handler
must have already detected a START condition. Both of these handlers are further held back from operation until the user requests a
hang event.

Meanwhile, the main loop checks for a trigger button press. Once debounced, it starts a hang event by setting a flag which the
interrupt handlers check.

If a hang event has occurred, as indicated by a flag set by the SCL interrupt handler, the main loop delays a set amount, then raises
/RST and turns off the LED.

Note that every hang event increments a counter of SCL pulses, so every hang event starts at a different bit position in an I2C transaction.


## Setup

Connections:

1. SCL: GPIO 2; input
2. SDA: GPIO 3; input
3. /RST: GPIO 4; output to reset target board
4. TRIG: GPIO 5; push button to trigger hang
5. LED: GPIO 13; activity LED

The trigger button should have one terminal grounded and the other connected to GPIO 5.

