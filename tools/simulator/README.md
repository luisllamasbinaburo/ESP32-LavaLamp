# LavaLamp desktop simulator

Build from the repository root with CMake 3.16 or later and a C++17 compiler.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/tools/simulator/lamp_sim tools/simulator/frames
~~~

For Visual Studio use build/tools/simulator/Release/lamp_sim.exe. For MinGW on Windows add -G "MinGW Makefiles" to the configure command.

The optional directory argument selects the output folder. The simulator writes 160 numbered PPM frames at 50 ms intervals and four named stills. Matching files are overwritten. At 2.5 seconds the simulator stirs the wax. At 6.5 seconds it captures all three palettes at the same instant.

On Windows, run ./tools/simulator/make_images.ps1 in PowerShell with ImageMagick 7 on PATH to generate the GIF and PNGs in docs/images.

The tests cover pause, tilt response, repeated stirring and vessel bounds, consistent simulation across different frame intervals, theme cycling, byte order, partial strips, buffer guards and both output sizes. They expect the default settings in Config.h.
