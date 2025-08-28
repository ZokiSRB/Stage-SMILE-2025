You can see the image if you want an example of the circuit (of course the position of the connector and the board are incorrect)
To test the driver, simply insmod it and type the following commands while connecting the gpio 17 and 21 (resistor can be used for security (1k ohm) but be careful to never link to GPIO in OUT mode) together:
    -echo 533   > /sys/class/gpio/export
    -echo out  > /sys/class/gpio/gpio21/direction
    -echo 533	> /sys/class/gpio/gpio21/value
    -echo 0	> /sys/class/gpio/gpio21/value

Then type dmesg to see if it has received the IRQ