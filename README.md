# ESP32-LavaLamp

A pocket lava lamp for the M5StickC Plus. Tilt the device to redirect the wax, or tap A to stir it and watch the drops stretch, merge and separate.

<p align="center"><img src="docs/images/demo.gif" width="275" alt="Glowing orange wax rising through violet liquid in a silver lamp"></p>

![ESP32](https://img.shields.io/badge/platform-ESP32-blue)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-orange)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![License](https://img.shields.io/badge/license-Apache--2.0-blue)

## Controls

| Input | Action |
|---|---|
| Tilt | Change the direction of convection using the accelerometer |
| Tap A | Stir the wax |
| Hold A | Pause or resume motion |
| Tap B | Cycle amber, turquoise and rose |

The small light in the base switches from turquoise to amber while paused. Colour changes still work. When the device lies flat, the simulation uses the bottom of the display as the warm end.

![Three colour themes](docs/images/themes.png)

## How it works

Nine drops carry position, velocity, radius and a temperature value. Heating at the lower end makes them rise. Cooling at the upper end sends them down. A soft repulsion keeps centres apart while drag slows the flow. Tilting moves the warm and cool regions with the simulated gravity vector.

The renderer adds smooth, overlapping fields for the drops and the two wax pools. One threshold outlines the wax. When two fields overlap, they form a continuous neck that narrows and splits as the drops drift apart. The field gradient supplies highlights. A separate pass shades the glass edges and metal fittings.

| Convection | After stirring |
|---|---|
| ![Rising wax](docs/images/lamp.png) | ![Stirred wax](docs/images/flow.png) |

[Config.h](LavaLamp/Config.h) sets Gravity (48), Drag (1.6) and TiltGain (1). The 135 × 240 RGB565 canvas and 69 × 121 field use 81,498 bytes.

This is a stylized visual simulation. The ESP32 generates every frame in C++ and transfers it in alternating eight-row DMA strips. The default 25 ms minimum frame interval caps refresh at 40 FPS.

## Hardware and setup

| Board | Portrait output |
|---|---|
| M5StickC Plus | Native 135 × 240 |
| M5Stack Core2 | 180 × 320 centred on 240 × 320 |

1. Install the M5Stack board package in Arduino IDE and select your board.
2. Install [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX), both version 0.3.1.
3. Open [LavaLamp.ino](LavaLamp/LavaLamp.ino), select the serial port and upload.
4. Open the serial monitor at 115200 baud for memory usage and frame timing.

To compile with local library copies, start in a fresh checkout with Git, Arduino CLI and m5stack:esp32 2.0.8 installed.

~~~sh
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5GFX.git build/M5GFX
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5Unified.git build/M5Unified
arduino-cli compile --fqbn m5stack:esp32:stickc_plus --library build/M5GFX --library build/M5Unified LavaLamp
arduino-cli compile --fqbn m5stack:esp32:core2 --library build/M5GFX --library build/M5Unified LavaLamp
~~~

Physical display timing and accelerometer orientation still need testing on a device.

## Desktop simulator

The [simulator](tools/simulator/README.md) runs the same renderer as the ESP32. With CMake, a C++17 compiler and ImageMagick 7 on PATH, run the following in PowerShell.

~~~powershell
./tools/simulator/make_images.ps1
ctest --test-dir build -C Release --output-on-failure
~~~

~~~text
LavaLamp/
├── LavaLamp.ino      Display, DMA, controls and serial diagnostics
├── Config.h            Shared settings
└── Lamp.h / .cpp       Simulation and rendering
tools/simulator/        Desktop demo and image export
tests/                  CTest checks
docs/images/            Generated GIF and PNGs
~~~

## License

[Apache License 2.0](LICENSE). Based on the display and simulator code from [ESP32-OneRing](https://github.com/luisllamasbinaburo/ESP32-OneRing) and [ESP32-DrStrangePortal](https://github.com/luisllamasbinaburo/ESP32-DrStrangePortal) by [Luis Llamas](https://www.luisllamas.es).
