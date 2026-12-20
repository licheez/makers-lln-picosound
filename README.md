# MakersLLN — PicoSound

### See sound in color.

![Arduino AVR](https://img.shields.io/badge/Arduino-AVR-00979D?logo=arduino&logoColor=white)
![C++11](https://img.shields.io/badge/C++-11-00599C?logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/Build-CMake-064F8C?logo=cmake&logoColor=white)
[![License MIT](https://img.shields.io/badge/License-MIT-blue)](LICENSE)

[![Arduino Library Manager](https://www.ardu-badge.com/badge/MakersLLN%20PicoSound.svg)](#-arduino-library-manager)
[![Latest GitHub release](https://img.shields.io/github/v/release/licheez/makers-lln-picosound?logo=github&label=Release)](https://github.com/licheez/makers-lln-picosound/releases/latest)
[![CI on main](https://github.com/licheez/makers-lln-picosound/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/licheez/makers-lln-picosound/actions/workflows/ci.yml)
[![Native coverage](https://img.shields.io/badge/Native_coverage-100%25_required-brightgreen)](#-native-tests-and-coverage)

**Contents**

[Introduction](#-introduction) · [Key features](#-key-features) ·
[How it works](#-how-it-works) · [Installation](#-installation) ·
[Quick start](#-quick-start) · [Examples](#-examples) ·
[Public API](#-public-api) · [Choosing the right settings](#-choosing-the-right-settings) ·
[Performance and limitations](#-performance-and-limitations) ·
[Development](#-development) · [Continuous integration](#-continuous-integration) ·
[MakersLLN Pico family](#-makerslln-pico-family) · [License and author](#-license-and-author)

## 📘 Introduction

Can you tell a bass note from a whistle by looking at an LED?

PicoSound is a lightweight Arduino library that measures sound levels in
three frequency bands using an analog microphone. On a classic Nano
(ATmega328P), you can use the low, mid and high levels to drive the red,
green and blue channels of an RGB LED.

PicoSound is part of the [MakersLLN Pico family](#-makerslln-pico-family).
Start with [DominantRgb](#-quick-start) to see which bands stand out.
Then try [DirectRgb](examples/DirectRgb/DirectRgb.ino) with the same music
and listen for changes in volume as you watch the LED.

## ✨ Key features

- Read the original signal level and three band levels together on a 0–255 scale.
- Choose two cutoff frequencies to suit the sounds you want to explore.
- Use `dominant()` to highlight the strongest bands while keeping the original readings.
- Collect at most one sample per `sync()` call without waiting for a full window.
- Use fixed-point arithmetic in C++11 without dynamic allocation or extra libraries.

## 📈 How it works

### 🎙️ From a microphone to three bands

The microphone turns changes in air pressure into a varying voltage.
PicoSound samples that voltage and uses two filters to separate it into
three bands. The default cutoffs are **340 Hz** and **800 Hz**.

| Band | Example tone | Channel in the RGB sketches |
| --- | ---: | --- |
| Low | 100 Hz | 🔴 Red |
| Mid | 500 Hz | 🟢 Green |
| High | 1,500 Hz | 🔵 Blue |

These are the tones used in the [filter tests](tests/DspEngineTests.cpp).
The transitions are gradual. A tone near a cutoff can light two channels,
and a musical note can contain harmonics in several bands.

### 📏 Measuring a window

PicoSound groups **128 consecutive samples** into a measurement window.
At the nominal rate of 4,000 samples per second, each window spans **32 ms**.
For each signal, the processor subtracts the smallest sample from the
largest to obtain its **peak-to-peak amplitude**.

The Nano's analog-to-digital converter (ADC) reads values from 0 to 1,023.
PicoSound scales all four amplitudes in the same way. A span of 1,023
counts maps to 255. It rounds down fractional levels and caps them at 255.
It measures `raw` separately because the three bands can reach
their peaks at different times. Adding their levels cannot reconstruct `raw`.

### 🎨 Measured and relative levels

How can the same sound produce different colors? Suppose one window has
`raw = 120` and measured band levels of 100, 92 and 80. Each sketch
uses pulse-width modulation (PWM) to set the brightness of each color
channel. Compare the values it sends to `analogWrite()`.

The curves show the calculated gain of each band for a steady tone.
A gain of 1 means the band retains the full amplitude of the input.
The dashed lines mark the cutoffs. The dots show which band responds
most strongly to each test tone. The bars below compare the three
sketches using the same example window.

![PicoSound filter responses overlap at the 340 Hz and 800 Hz cutoffs. The 100, 500 and 1,500 Hz tones favor low, mid and high respectively. The three sketches convert the same band levels to the PWM values listed below.](extras/documentation/sound-bands.svg)

| Sketch | Red | Green | Blue | What determines brightness |
| --- | ---: | ---: | ---: | --- |
| [DirectRgb](examples/DirectRgb/DirectRgb.ino) | 100 | 92 | 80 | Each band's measured amplitude |
| [DominantRgb](examples/DominantRgb/DominantRgb.ino) | 255 | 141 | 0 | Each band's strength relative to the strongest |
| [WeightedDominantRgb](examples/WeightedDominantRgb/WeightedDominantRgb.ino) | 100 | 23 | 20 | The strongest level and one quarter of each weaker level by default |

`sound.dominant()` maps every band tied for the maximum to **255**.
Bands at or below **82%** of that maximum map to zero. In this example,
green reaches 92%. It is 10 percentage points into the remaining 18-point
range, so its PWM value is `255 × 10 / 18` rounded down to **141**.

If `raw < 2` or all three bands are zero, `dominant()` returns three zeros.
Above that threshold even a quiet sound can produce a bright color.
The weighted example applies its own rules in the sketch.

<details>
<summary>How the filters split each sample</summary>

The [DSP engine](src/detail/DspEngine.cpp) applies a first-order high-pass
filter at the upper cutoff to obtain the high band. It subtracts that
output from the input, then applies a second high-pass filter at the
lower cutoff to the remainder. This gives the mid band. Subtracting the
mid band from the remainder gives the low band.

Each filter uses the cutoff `fc` and the nominal sample rate `fs`.

```text
k = tan(pi * fc / fs)
b = 1 / (1 + k)
a = 2 * b - 1
output = b * (input - previousInput) + a * previousOutput
```

PicoSound computes the coefficients in floating point during `begin()`.
It stores the coefficients with 14 fractional bits (Q14) and the samples
with three fractional bits. Quantization limits how closely a cutoff can
approach zero or the Nyquist frequency.

</details>

## 📦 Installation

This guide covers MakersLLN PicoSound **1.0.0** for Arduino AVR.

### 📚 Arduino Library Manager

1. Open **Library Manager** in the Arduino IDE.
2. Search for **MakersLLN PicoSound** and click **Install**.
3. Open **File → Examples → MakersLLN PicoSound** to find all five sketches.

Choose **DominantRgb** and follow the [Quick start](#-quick-start) to
connect the microphone and RGB LED.

### 💻 Arduino CLI

```sh
arduino-cli lib update-index
arduino-cli lib install "MakersLLN PicoSound"
```

### 📂 Install from a ZIP file

1. Open the [latest stable release](https://github.com/licheez/makers-lln-picosound/releases/latest).
2. Under **Assets**, download **Source code (zip)** and leave it compressed.
3. In the Arduino IDE, choose **Sketch → Include Library → Add .ZIP Library…**
   and select the downloaded file.

### 🛠 Use a local checkout

Clone the repository into the `libraries` folder of your Arduino sketchbook
and restart the IDE. Keep the entire repository together, with
[`library.properties`](library.properties) at its root. If you already have
a checkout elsewhere, [compile with Arduino CLI](#-compile-without-hardware)
directly from that directory to avoid installing a second copy.

## 🚀 Quick start

### 💡 Light an RGB LED with sound

Use a classic Nano (ATmega328P), a USB data cable, a MAX4466 microphone
amplifier module, a common-cathode RGB LED, three 220 Ω resistors, a
breadboard and jumper wires. Disconnect power before wiring the Nano.

| Component connection | Arduino Nano pin | Connection |
| --- | --- | --- |
| MAX4466 `OUT` | `A0` | Direct |
| MAX4466 `VCC` | `3.3V` | Microphone module supply |
| MAX4466 `GND` | `GND` | Shared ground |
| RGB LED common cathode | `GND` | Shared ground |
| RGB LED red anode | `D9` | Through one 220 Ω resistor |
| RGB LED green anode | `D10` | Through one 220 Ω resistor |
| RGB LED blue anode | `D11` | Through one 220 Ω resistor |

Use a separate resistor for each color channel. The microphone supply shown
here follows the [Adafruit MAX4466 wiring guide](https://learn.adafruit.com/adafruit-microphone-amplifier-breakout/assembly-and-wiring).

Connect the Nano over USB. Open
**File → Examples → MakersLLN PicoSound → DominantRgb** in the Arduino IDE.
Select **Arduino Nano**, the **ATmega328P** processor and the serial port,
then upload the sketch.

```cpp
#include <PicoSound.h>

using makerslln::picosound::BandLevels;
using makerslln::picosound::PicoSoundProcessor;
using makerslln::picosound::SoundLevels;

namespace
{
    constexpr uint8_t RED_PIN = 9;
    constexpr uint8_t GREEN_PIN = 10;
    constexpr uint8_t BLUE_PIN = 11;

    PicoSoundProcessor dsp(A0);
}

/** @brief Configures the RGB pins and starts the processor with default cutoffs. */
void setup()
{
    pinMode(RED_PIN, OUTPUT);
    pinMode(GREEN_PIN, OUTPUT);
    pinMode(BLUE_PIN, OUTPUT);
    dsp.begin();
}

/** @brief Displays the relative band levels when the processor publishes a window. */
void loop()
{
    const SoundLevels sound = dsp.sync();

    if (sound.updated)
    {
        const BandLevels levels = sound.dominant();
        analogWrite(RED_PIN, levels.low);
        analogWrite(GREEN_PIN, levels.mid);
        analogWrite(BLUE_PIN, levels.high);
    }
}
```

Play music near the microphone. Listen for a bass line and watch for red.
Try a higher note and look for green or blue. When several bands are
close to the strongest one, their colors mix. Three equal nonzero band levels
can make the LED look white when `raw` is at least 2.

## 🧩 Examples

### 🎨 Compare three ways to display the same sound

Use the [Quick start wiring](#-quick-start) for all three sketches.
Play the same passage at two volumes and keep the microphone in place.

| Sketch | What to try |
| --- | --- |
| [DirectRgb](examples/DirectRgb/DirectRgb.ino) | Turn the volume down and watch the LED dim. |
| [DominantRgb](examples/DominantRgb/DominantRgb.ino) | Listen for a change of instrument and watch the color shift, even at low volume. |
| [WeightedDominantRgb](examples/WeightedDominantRgb/WeightedDominantRgb.ino) | Change `NON_DOMINANT_SHIFT` from 2 to 3 to reduce weaker channels from one quarter to one eighth. |

### 🔬 Inspect the measurements

Open [NanoValidation](examples/NanoValidation/NanoValidation.ino) with the
same wiring. In the Serial Monitor at **115200 baud**, compare `Raw`,
`Low`, `Mid` and `High` with the relative colors on the LED.

### 🔧 Compile without hardware

[BuildSmokeTest](examples/BuildSmokeTest/BuildSmokeTest.ino) has empty
`setup()` and `loop()` functions. It checks that Arduino can find
`PicoSound.h`. Compile `DominantRgb` as well to exercise the processor API.
Install Arduino CLI and run these commands from the repository root.

```sh
arduino-cli core update-index
arduino-cli core install arduino:avr@1.8.8
arduino-cli compile --fqbn arduino:avr:nano:cpu=atmega328 --library . examples/BuildSmokeTest
arduino-cli compile --fqbn arduino:avr:nano:cpu=atmega328 --library . examples/DominantRgb
```

These commands compile the local checkout without uploading firmware.

## 📖 Public API

Include [`<PicoSound.h>`](src/PicoSound.h). The public types are in the
`makerslln::picosound` namespace.

### 🎙️ PicoSoundProcessor

| [Member](src/PicoSoundProcessor.h) | Contract |
| --- | --- |
| `explicit PicoSoundProcessor(uint8_t analogPin)` | Bind an input such as `A0` for the processor's lifetime without accessing hardware. |
| `const char* begin(float lowCutoffHz = 340.0f, float highCutoffHz = 800.0f)` | Initialize the filters and sampling clock. Return `nullptr` on success or a static error message on failure. |
| `SoundLevels sync()` | Read at most one sample when due and return the most recent complete levels by value. |

Call `sync()` on **every pass through `loop()`**. Use `sound.updated` to
decide when to refresh the display. Waiting 32 ms between calls would
skip the samples needed to build a window.

### 📊 SoundLevels and BandLevels

| [SoundLevels field](src/PicoSoundTypes.h) | Type | Meaning |
| --- | --- | --- |
| `raw` | `uint8_t` | Peak-to-peak level of the unfiltered microphone signal |
| `low`, `mid`, `high` | `uint8_t` | Peak-to-peak levels of the three filtered bands |
| `updated` | `bool` | True only on the call that publishes a complete window |

Before a successful `begin()`, `sync()` reads neither the clock nor the
microphone. The four levels stay at zero and `updated` stays false until
the first complete window. Between windows the previous levels remain
available with `updated == false`. Each new window sets `updated` to true,
even if all four levels repeat.

`BandLevels SoundLevels::dominant() const` returns three relative
`uint8_t` values named `low`, `mid` and `high`. It uses the stored levels
regardless of `updated` and leaves the original measurements intact.
See the [PWM comparison](#-measured-and-relative-levels).

## 🎛 Choosing the right settings

### 🎚️ Cutoff frequencies

Start with `dsp.begin()`. To explore the effect of the upper cutoff,
replace that call in the [Quick start](#-quick-start) with
`dsp.begin(340.0f, 1200.0f)`. Play the same passage again. Listen for
sounds around 1 kHz and compare the green and blue channels.

Both cutoffs must satisfy **`0 < lowCutoffHz < highCutoffHz < 2000`**
in hertz. Each successful `begin()` clears the measurements, resets the
filters and schedules the first sample 250 µs later. Invalid cutoffs,
including NaN and infinity, leave the current configuration, partial
window and last published levels intact. Check the returned error message
when the settings come from user input.

### 🔇 Background noise

If the LED stays bright in a quiet room, inspect `raw` in
[NanoValidation](examples/NanoValidation/NanoValidation.ino). Background
noise can exceed the fixed threshold in `dominant()`. To experiment with
a higher threshold, adjust `MIN_RAW_LEVEL` in
[WeightedDominantRgb](examples/WeightedDominantRgb/WeightedDominantRgb.ino).
That sketch starts at 3 and lets you change the display without changing
the filters.

## 📊 Performance and limitations

| Parameter | Value |
| --- | --- |
| Reference board | Classic Arduino Nano (ATmega328P), Arduino AVR |
| Analog input | 10-bit ADC readings, 0–1023 |
| Nominal sample rate | 4,000 Hz, one slot every 250 µs |
| Window | 128 samples, nominally 32 ms, no overlap |
| Maximum accepted lateness within a slot | 20 µs |

### ⏱️ Sampling in a cooperative loop

The [processor](src/PicoSoundProcessor.cpp) checks `micros()` and performs
one synchronous `analogRead()` when a sample is due and within tolerance.
It returns without waiting for the next slot and skips missed readings.

Across consecutive windows the filters keep their history. A missed slot
or a call more than 20 µs into a due slot discards the partial window
and restarts the filters with the same cutoff frequencies. The previous
levels remain available while PicoSound collects a fresh window.

Keep the loop short. On the Nano, even calculating relative levels and
updating the LED can occasionally cost a sampling slot. Long serial
writes or delays can prevent a window from completing. Use the
[timing mode](#-hardware-validation) to check your setup.

### 🔎 Interpreting the results

At the [nominal sampling rate](src/detail/SamplingParameters.h), the
Nyquist frequency is 2 kHz. Higher frequencies can appear in lower bands through
aliasing. The levels describe signal amplitude on an 8-bit scale. They
cannot tell you the exact pitch or a calibrated sound pressure level.
The sketch controls effects such as peak holding and brightness decay.

## 🛠 Development

Install CMake 3.21 or later, Ninja, Git and a C++11 compiler. Run the
commands below from the repository root. CMake fetches Google Test 1.12.1
on the first native configuration.

| [CMake preset](CMakePresets.json) | Purpose | Output directory |
| --- | --- | --- |
| `native-tests` | Build and run Google Test on the host | `build/native-tests/` |
| `native-coverage` | Check line, function and branch coverage with GCC | `build/native-coverage/` |
| `arduino-avr` | Build the AVR library and Nano sketches | `build/arduino-avr/` |

In CLion, open the repository root and enable the three presets under
**Settings → Build, Execution, Deployment → CMake**. Select `native-tests`
and the `picosound_tests` Google Test configuration to run or debug tests.
Keep machine-specific paths in your local toolchain settings or an ignored
`CMakeUserPresets.json`.

### 🧪 Native tests and coverage

```sh
cmake --preset native-tests
cmake --build --preset native-tests
ctest --preset native-tests
```

The [smoke test](tests/SmokeTests.cpp) checks the public header.
The [processor tests](tests/PicoSoundProcessorTests.cpp) simulate the
clock and microphone to check sampling deadlines, missed slots and clock
rollover. The [DSP tests](tests/DspEngineTests.cpp) exercise filters and
window boundaries. The [level tests](tests/SoundLevelsTests.cpp) verify
the relative mapping across the full 8-bit range.

For coverage, use GCC with its matching `gcov`. Install `gcovr` in your
active Python environment and make sure CLion can find it on `PATH`.

```sh
python -m pip install gcovr==8.6
cmake --preset native-coverage
cmake --build --preset native-coverage --target coverage
```

The `coverage` target clears old counters, runs CTest and writes
`coverage.txt` and `coverage.json` under `build/native-coverage/`.
The build requires **100% coverage of executable lines, functions and
branches** in instrumented code under `src/`. Each project-wide total
must be positive and match its covered count exactly. Native tests
supply their own clock and analog input, so the AVR adapter
[`ArduinoAdapter.cpp`](src/infrastructure/ArduinoAdapter.cpp) is outside
this coverage report.

The Nano build disables C++ exceptions. The native report uses
`--exclude-throw-branches` to omit exception paths marked by gcov.
To inspect all branches, including those paths, run the following command
from the repository root after the coverage build. Use the same `gcov`
on `PATH` as the build. This command leaves the two reports intact.

```sh
gcovr --root . --filter "src/" --txt-metric branch build/native-coverage
```

### 🔌 Arduino Nano

After installing Arduino CLI and the AVR core as shown in
[Compile without hardware](#-compile-without-hardware), make sure CMake can
find `arduino-cli` on `PATH`.

```sh
cmake --preset arduino-avr
cmake --build --preset arduino-avr
```

The [AVR toolchain](cmake/arduino-avr.cmake) uses Arduino CLI to locate
the compiler and board headers. CMake builds `libpicosound.a` and two
sketches for `arduino:avr:nano:cpu=atmega328`. The `arduino-smoke` target
compiles [BuildSmokeTest](examples/BuildSmokeTest/BuildSmokeTest.ino).
The `dsp-poc` target compiles the original
[three-band experiment](extras/poc/DSP_05_RGB_ThreeBands/DSP_05_RGB_ThreeBands.ino),
which uses its own sampling settings.

### 💡 Hardware validation

[NanoValidation](examples/NanoValidation/NanoValidation.ino) defaults to
the visual test with serial output. Its separate timing mode records
4,000 intervals between ADC reads and prints the results after acquisition
stops. Follow the instructions in the sketch header to build with
`PICOSOUND_MEASURE_ADC` and a temporary library copy. The sketch supplies
its own clock and ADC adapter in that mode.

## 🔄 Continuous integration

The [GitHub Actions workflow](https://github.com/licheez/makers-lln-picosound/blob/main/.github/workflows/ci.yml)
runs on pushes to `main` and on pull requests. The native job runs tests,
checks [line, function and branch coverage](#-native-tests-and-coverage)
and uploads available reports as `pico-sound-coverage` even if the coverage
check fails. The AVR job builds the library,
`BuildSmokeTest` and the three-band experiment for the classic Nano.

## 🔗 MakersLLN Pico family

Each library works independently. Search for **MakersLLN** in the Arduino
Library Manager to find all three.

| Library | What you can do |
| --- | --- |
| **MakersLLN PicoSound** | Measure how sound levels change in low, mid and high frequency bands. |
| [MakersLLN PicoSonic](https://github.com/licheez/makers-lln-picosonic) | Measure distance with an HC-SR04 ultrasonic sensor while your sketch keeps running. |
| [MakersLLN PicoPulse](https://github.com/licheez/makers-lln-picopulse) | Turn a rise in an 8-bit signal into a pulse with instant attack and gradual decay. |

## 📄 License and author

PicoSound is distributed under the [MIT License](LICENSE). © 2026 pvWay.

**MakersLLN** · [makerslln.be](https://makerslln.be) · [contact@makerslln.be](mailto:contact@makerslln.be)
