# Sony camera boom remote

I wrote [this Arduino sketch](Boom-Remote/Boom-Remote.ino) in 2022 to control a Sony camera from the other end of a boom. Moving the joystick left or right changes the zoom speed, and pressing it sends a focus command.

## Talking to the camera

I used an oscilloscope to look at the exchange between the camera and the remote when the camera powers on. The sketch responds to that initial handshake, then checks each reply before it acknowledges the command. I used a separate serial port for the camera (UART1, 9600 baud, 8E1) so I could still read the debug output over USB.

The command tables in the sketch have eight zoom speeds in each direction. The sketch sends a stop command when the joystick returns to center. The original Aeronavics wiki page referenced in the code is no longer available at that address.

## Build notes

This is the original prototype code. It compiles for the ESP32 Dev Module with Arduino-ESP32 2.0.17 and [Better Joystick](https://github.com/leonrode/better-joystick) 1.0.2. My copy of `BetterJoystick.h` uses `4096` for `UPPER_RES_BOUND`, so check that setting if you're using a different copy.

The camera pin names are from the camera's perspective. In `hwSerial.begin()`, GPIO 33 is the ESP32's receive pin and GPIO 32 is its transmit pin. The joystick uses GPIO 25 and 26 for the axes and GPIO 27 for the switch.

The sketch assumes a complete reply fits in one serial read. It doesn't handle partial or back-to-back replies reliably. The build check didn't include a camera.
