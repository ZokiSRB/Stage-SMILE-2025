To use the code : Simply compile and add it to your Pi 4 and then insmod it 
See the image if you want an example of the circuit (of course replace the board with the pi 4 and the pin to the correct position)
Connect GPIO 21 to the anode (positive leg) of the LED through a 330-ohm resistor, and connect the cathode (negative leg) of the LED to the GND pin.
Then you can run the user space code to control the period of the led with the argument -p (-p 100000000 ) for example
evl ps -l can also be used to see the status of the thread