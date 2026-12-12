# MakersLLN — PicoSound

![Arduino AVR](https://img.shields.io/badge/Arduino-AVR-00979D?logo=arduino&logoColor=white)
![C++11](https://img.shields.io/badge/C++-11-00599C?logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/Build-CMake-064F8C?logo=cmake&logoColor=white)
[![License MIT](https://img.shields.io/badge/License-MIT-blue)](LICENSE)

PicoSound (Pico Sound Processor) is a lightweight Arduino library in
development for educational projects that explore the frequency content of
sound. The reference board is the classic Arduino Nano with an ATmega328P.

## 🛠️ Development

Install CMake 3.21 or later, Ninja, Git, and a native C++ compiler. CMake
fetches Google Test on the first native configure. For coverage, use GCC
with its matching gcov and install gcovr in an environment on your PATH.

```sh
python -m pip install gcovr==8.6
```

In CLion, open the repository root as a CMake project and enable the
`native-tests`, `native-coverage`, and `arduino-avr` configure presets
in **Settings → Build, Execution, Deployment → CMake**. Use a GCC
toolchain for `native-coverage` and make `gcovr` and `arduino-cli`
available to the corresponding build environments. For machine-specific
settings, use the local toolchain configuration or an ignored
`CMakeUserPresets.json`.

### 🧪 Native tests and coverage

Run from the repository root.

```sh
cmake --preset native-tests
cmake --build --preset native-tests
ctest --preset native-tests

cmake --preset native-coverage
cmake --build --preset native-coverage --target coverage
```

The `coverage` target runs CTest with fresh counters and writes
`coverage.txt` and `coverage.json` under `build/native-coverage/`.
The report covers executable lines under `src/`. The target enforces
100% when executable lines are present. At initialization, it reports an
empty coverage scope.

### 🔌 Arduino Nano

Install Arduino CLI and the AVR core, then run the AVR preset from the
repository root. The preset locates the AVR compiler through Arduino CLI.

```sh
arduino-cli core update-index
arduino-cli core install arduino:avr@1.8.8
cmake --preset arduino-avr
cmake --build --preset arduino-avr
```

The build produces the AVR library and compiles both the
[library integration sketch](examples/BuildSmokeTest/BuildSmokeTest.ino)
and the [DSP proof of concept](poc/DSP_05_RGB_ThreeBands/DSP_05_RGB_ThreeBands.ino)
for `arduino:avr:nano:cpu=atmega328`.
