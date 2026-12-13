# ESP32-Halloween

A smiling pumpkin hosts a lantern party in a moonlit garden. Little bats flap past the cottage, fireflies drift through the flowers and a friendly ghost floats up to say hello. The eight-second animation starts automatically.

<p align="center"><img src="docs/images/demo.gif" width="432" alt="The pumpkin and its friends on a simulated M5StickC Plus"></p>

[Watch the full animation](docs/images/halloween.gif)

## Controls

| Action | ESP32 | Windows |
|---|---|---|
| Call the ghost | Tap A | Z |
| Change the sky and moon colours | Tap B | X |
| Pause or resume | Hold A | Space |
| Move the pumpkin and moon | Tilt the device | Arrow keys |

![Three evening skies](docs/images/themes.png)

## Hardware

Install the M5Stack board package, [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX). The build targets m5stack:esp32 2.0.8 with both libraries at 0.3.1. Open [Halloween.ino](Halloween/Halloween.ino) in Arduino IDE, choose M5StickC Plus or Core2, select the serial port and upload.

The M5StickC Plus uses its native 240 × 135 display. Core2 centres a 320 × 180 image. [Config.h](Halloween/Config.h) sets brightness, tilt sensitivity and the minimum frame interval. Monitor frame timing at 115200 baud.

## Animation

[Scene.cpp](Halloween/Scene.cpp) draws each frame in RGB565. The pumpkin uses overlapping shaded ribs, moving eyelids and a smiling mouth. The ghost rises and settles along a sine curve. A 25 ms time step keeps the animation in sync across displays. The sketch transfers the image in alternating DMA strips.

![A friendly visitor](docs/images/action.png)

## Desktop simulator

Build with CMake 3.16 or later and a C++17 compiler.

~~~powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
~~~

Open Halloween.exe in build/tools/simulator or its Release subdirectory. Press Escape to close. See [simulator notes](tools/simulator/README.md) to regenerate the previews.

## License

[Apache License 2.0](LICENSE). Original artwork drawn in C++. The sketch and simulator build on ESP32-PhotonCube and ESP32-DrStrangePortal by Luis Llamas.
