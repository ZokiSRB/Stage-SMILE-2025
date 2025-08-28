GPIO example that works with libevl.
This program toggles a GPIO pin periodically using an EVL thread which sleep periodically.
It is designed for the Raspberry Pi 4, but if you want to use it with another board, you'll need to modify the beginning of the code where the GPIO base address is initialized.

Arguments:
    -g <gpio>: set the GPIO pin (default: 21)
    -p <period_ns>: set the toggling period in nanoseconds (default: 200000000)

The circuit (see the png for reference) should be a pi 4 with the annode conencted trough a 330 ohm resistor to gpio 21 and an cathode connected to GDN 