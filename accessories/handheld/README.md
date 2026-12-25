# Handheld controller

One thumb stick and two buttons for the puck, on a small ESP32-C3 board of its own. It plugs into the puck's I2C socket.
The stick works as tilt, so every tilt game answers to it, and tilting and touching the puck still work. In Rimshot the
stick alone reaches only part of the rim, so tip the puck as well. The puck looks
for the controller by itself; there is nothing to switch on.

The buttons are read but no game uses them yet. **This has not run on real hardware yet:** the logic is tested on a
computer and the program builds. There is no case for it here yet either.

Two things to know:

- Leave the stick alone while a game says "Hold it like this". The game takes that moment for the middle. A stick already
  held when the game opens does nothing until you let go once.
- The controller sleeps when the puck does: five seconds after the last traffic on the wires. It wakes with the puck. A
  Super Mini's red power light and the stick still use a little, so unplug it if the puck will lie unused for days. It
  stays awake while a computer is on its USB.

## Parts

- ESP32-C3 Super Mini (any ESP32-C3 board with these pins will do)
- An analog thumb stick with two potentiometers (GND, VCC, X, Y)
- Two push buttons
- A 4-wire lead for the puck's I2C socket (1.0 mm pitch)

## Wiring

| Super Mini | Goes to |
| --- | --- |
| 3.3 | The stick's VCC, and 3V3 on the puck's socket |
| G | The stick's GND, one leg of each button, and GND on the puck's socket |
| 0 | Stick X |
| 1 | Stick Y |
| 3 | Left button |
| 4 | Right button |
| 6 | SDA on the puck's socket |
| 7 | SCL on the puck's socket |

- Leave 2, 8 and 9 free: they decide how the chip starts.
- Leave 5V free. The puck gives 3.3 V.
- **Read the names printed beside the puck's socket** and check GND and 3V3 with a meter before you connect anything. The
  colours of a ready-made lead may not match.
- **Never connect the controller's USB while the puck powers it.** Two supplies would meet on the 3.3 pin.

## Flash it

With only USB connected, not the puck:

```sh
pip install -r ../../platform/requirements.txt
pio run -t upload
pio device monitor
```

If the upload cannot connect, hold BOOT while you plug the USB in. The monitor prints five lines a second:

```
[handheld] x=0 y=0 left=0 right=0 centred=1 i2c=1
```

Pushing the stick right should make `x` go to 127, and toward you `y` to 127. If one goes the other way, flip `SIGN_X` or
`SIGN_Y` in `src/main.cpp`. If they are swapped, swap `PIN_X` and `PIN_Y`.

The stick finds its centre each time it gets power, so leave it alone for that moment. Held all the way over, `centred`
stays 0 and the stick does nothing until you let go. Held partly over, it pulls to one side until it has rested for
about three seconds. The chip's converter tops out near 2.5 V, so on a 3.3 V supply the stick
is all the way over at about half its travel.

On the puck, send `pad` over the serial console to see what arrives:

```
[pad] here=1 x=0 y=0 left=0 right=0 reads=5120 misses=0
```

## Protocol

For a controller on another board (a Raspberry Pi Pico, say). It is an I2C device at the 7-bit address `0x42`, on a 400 kHz
bus at 3.3 V. The puck writes no register number. It reads five bytes, once a frame:

| Byte | Holds |
| --- | --- |
| 0 | Version, `1` |
| 1 | Buttons: bit 0 left, bit 1 right, set while pressed; the rest 0 |
| 2 | X, signed, -127 to 127, 0 at rest, right is positive |
| 3 | Y, signed, -127 to 127, 0 at rest, toward the player is positive |
| 4 | Check: `0x5A` XOR bytes 0 to 3 |

- The controller does the centring and the dead zone. At rest it must send exactly 0.
- Have the answer ready before it is asked for, and **do not stretch the clock**: the puck's touch screen is on the
  same wires.
- The socket keeps its 3.3 V while the puck sleeps. Sleep when SDA has been high for a few seconds, and wake when it goes
  low: an awake puck talks to its touch screen many times a second. Missing the first read or two after that is fine.
- The puck probes the address every 3 seconds until something answers. Three failed or wrong reads in a row and it goes
  back to probing.

[`handheld_protocol.h`](../../apps/porthole/firmware/handheld_protocol.h) is the same in C++. Both programs include it.
