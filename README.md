# MakersLLN — PicoSound

### Lightweight Digital Sound Processing for Arduino

![Arduino AVR](https://img.shields.io/badge/Arduino-AVR-00979D?logo=arduino&logoColor=white)
![C++11](https://img.shields.io/badge/C++-11-00599C?logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/Build-CMake-064F8C?logo=cmake&logoColor=white)
[![License MIT](https://img.shields.io/badge/License-MIT-blue)](LICENSE)

**Contents**

[Introduction](#-introduction) · [Key features](#-key-features) ·
[Installation](#-installation) · [Quick start](#-quick-start) ·
[Understanding sound levels](#-understanding-sound-levels) ·
[Absolute versus relative levels](#-absolute-versus-relative-levels) ·
[Public API reference](#-public-api-reference) · [How it works](#-how-it-works) ·
[Performance and limitations](#-performance-and-limitations) ·
[Examples](#-examples) · [Development](#-development) ·
[License and author](#-license-and-author)

## 📘 Introduction

PicoSound (Pico Sound Processor) is a MakersLLN Arduino library for exploring
sound in workshops and beginner projects. It reads a microphone and measures
how much the signal varies in the low, mid, and high frequency bands.
Those three levels can drive sound-reactive RGB lighting, a simple band display,
or a classroom experiment comparing the sounds of different instruments.

## ✨ Key features

- **Simple API.** Select an analog input, call `begin()`, and call `sync()` in your sketch loop.
- **Cooperative sampling.** Each call takes at most one analog reading when a sample is due.
- **Compact C++11 implementation.** Fixed-size state, fixed-point processing, and no dynamic allocation.
- **Configurable cutoffs.** The defaults are 340 Hz and 800 Hz.
- **Hardware-independent DSP engine.** Sample processing is separate from Arduino acquisition and from the sketch's display.

## 📦 Installation

This guide covers MakersLLN PicoSound **1.0.0**.

1. Open the [PicoSound repository on GitHub](https://github.com/licheez/makers-lln-picosound) and choose **Code → Download ZIP**.
2. In the Arduino IDE, choose **Sketch → Include Library → Add .ZIP Library…** and select the downloaded archive. See the [Arduino IDE installation guide](https://support.arduino.cc/hc/en-us/articles/5145457742236-Install-libraries-in-the-Arduino-IDE).
3. Open **File → Examples → MakersLLN PicoSound → DominantRgb**, or paste the Quick Start sketch into a new sketch.

## 🚀 Quick start

[DominantRgb](examples/DominantRgb/DominantRgb.ino) uses an RGB LED to show
which frequency bands are strongest.

### Components

- Classic Arduino Nano (ATmega328P) and a USB data cable
- MAX4466 electret microphone amplifier module
- One common-cathode RGB LED
- Three 220 Ω resistors, a breadboard, and jumper wires

### Wiring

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

### Sketch

Select **Arduino Nano** with the **ATmega328P** processor and the board's serial
port in the Arduino IDE, then upload.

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

Play music near the microphone. Red represents low frequencies, green
represents mid frequencies, and blue represents high frequencies. The strongest
band lights its channel at full intensity. Bands close to it can add their own
colors, so the LED can change hue as the mix of frequencies changes.

## 📊 Understanding sound levels

PicoSound collects samples in consecutive, non-overlapping **measurement
windows**. For each signal, it subtracts the smallest sample in the window from
the largest. This difference is the **peak-to-peak amplitude**. The four
amplitudes share a fixed linear scale that maps 1,023 ADC counts to 255.
Fractional output levels are truncated, and values above full scale are capped at 255.

### `SoundLevels`

| Field | Type | Meaning |
| --- | --- | --- |
| `raw` | `uint8_t` | Peak-to-peak amplitude of the original microphone signal |
| `low` | `uint8_t` | Peak-to-peak amplitude of the low-frequency band |
| `mid` | `uint8_t` | Peak-to-peak amplitude of the mid-frequency band |
| `high` | `uint8_t` | Peak-to-peak amplitude of the high-frequency band |
| `updated` | `bool` | True when this call to `sync()` published a complete window |

PicoSound measures `raw` independently because the band peaks can occur at
different times. Until the first window is complete, the amplitudes are zero
and `updated` is false. Between windows, `sync()` returns the last amplitudes
with `updated` false. Every completed window sets it true, even when the
amplitudes repeat.

### `BandLevels`

| Field | Type | Meaning |
| --- | --- | --- |
| `low` | `uint8_t` | Low-band level relative to the strongest band, from 0 to 255 |
| `mid` | `uint8_t` | Mid-band level relative to the strongest band, from 0 to 255 |
| `high` | `uint8_t` | High-band level relative to the strongest band, from 0 to 255 |

## 🎨 Absolute versus relative levels

**DirectRgb** uses the measured levels as PWM values. A stronger signal in a
band increases that channel's brightness. When the three levels are similar,
the LED emits comparable amounts of red, green, and blue. The combined light
can look nearly white.

**DominantRgb** calls `sound.dominant()` to emphasize the strongest bands.
It maps the maximum to 255 and values at or below **82% of that maximum** to
zero. The remaining range is mapped linearly to 255 with integer truncation.

For example, consider one window with `raw = 120` and the following readings.

| Band | Measured level (DirectRgb PWM) | Share of maximum | Relative level (DominantRgb PWM) |
| --- | ---: | ---: | ---: |
| Low, red | 100 | 100% | 255 |
| Mid, green | 92 | 92% | 141 |
| High, blue | 80 | 80% | 0 |

The mid band sits 10 percentage points above the threshold, out of the 18
points between 82% and 100%. Scaling by `255 × 10 / 18` gives about 141.7, which
truncates to 141. Suppressing blue gives the display a warmer hue.
Bands tied for the maximum all receive 255, so a three-way tie can still
produce white light.

The relative result is all zeros when `raw < 2` or when all three measured
bands are zero. Above that silence gate, normalization discards absolute
volume information. A quiet room can still produce a fully illuminated
dominant color if background noise reaches the gate. Use the original
`SoundLevels` when you need amplitude information. Temporal dynamics,
adaptive silence detection, peak holding, and brightness decay are outside
PicoSound's scope.

## 📖 Public API reference

Include `<PicoSound.h>`. The public types are in `makerslln::picosound`.
See [PicoSoundProcessor.h](src/PicoSoundProcessor.h) and
[PicoSoundTypes.h](src/PicoSoundTypes.h).

```cpp
// Public members of PicoSoundProcessor
explicit PicoSoundProcessor(uint8_t analogPin);
const char* begin(float lowCutoffHz = 340.0f,
                  float highCutoffHz = 800.0f);
SoundLevels sync();
```

- **Constructor.** Binds a required analog input such as `A0` for the
  processor's lifetime. Hardware access starts with `begin()`.
- **`begin()`.** Initializes the filters, clock, and measurement state.
  Cutoffs are in hertz and must satisfy
  `0 < lowCutoffHz < highCutoffHz < sampleRate / 2`. At the nominal sample
  rate, the upper cutoff must be below 2,000 Hz. A successful call returns
  `nullptr`, clears previous levels, and schedules the first sample one
  interval later. With invalid cutoffs, including NaN and infinity, it
  returns a pointer to a static English error message that the caller may
  log or display. A failed call preserves any existing configuration and
  measurements.
- **`sync()`.** Advances acquisition and returns `SoundLevels` by value.
  It performs one synchronous analog read when a sample is due and accepted.
  It returns immediately when the next sample is still pending. Before
  successful initialization it returns zero levels with `updated` false
  without reading the clock or microphone.

```cpp
struct BandLevels
{
    uint8_t low;
    uint8_t mid;
    uint8_t high;
};

struct SoundLevels
{
    uint8_t raw;
    uint8_t low;
    uint8_t mid;
    uint8_t high;
    bool updated;

    BandLevels dominant() const;
};
```

`dominant()` returns a new `BandLevels` value using the stored amplitudes
and leaves `SoundLevels` intact. The method uses those amplitudes
independently of `updated`. Check the flag in your loop if you only want to act
on a new measurement.

## 🔍 How it works

1. `sync()` uses the Arduino clock to decide whether to read the microphone.
2. A first-order high-pass filter emphasizes the frequencies above the upper
   cutoff. PicoSound subtracts that output from the input to get the remainder.
3. A second first-order high-pass filter splits the remainder into the mid
   band and, by subtraction, the low band. The transitions around each cutoff
   are gradual, so a tone near a cutoff can contribute to both bands.
4. The engine tracks the minimum and maximum of the raw signal and all three
   bands. At the end of a window it publishes their scaled peak-to-peak
   amplitudes. Both filters retain their history across ordinary window boundaries.

An IIR filter uses feedback from its previous output, so each filter needs
only a small amount of history. PicoSound calculates filter coefficients in
floating point at startup. During acquisition it uses fixed-point arithmetic
to represent fractional values with integers.

<details>
<summary>Filter equations</summary>

The equations use the cutoff `fc` and the nominal sample rate `fs`.

```text
k = tan(pi * fc / fs)
b = 1 / (1 + k)
a = 2 * b - 1
output = b * (input - previousInput) + a * previousOutput
```

The implementation quantizes the coefficients to Q14 and represents samples
with three fractional bits. Quantization limits how closely a cutoff can
approach zero or the Nyquist frequency.

</details>

## ⏱️ Performance and limitations

| Parameter | Value |
| --- | --- |
| Nominal sampling rate | 4,000 Hz |
| Nominal sample interval | 250 µs |
| Samples per window | 128 |
| Nominal window duration | 32 ms |
| ADC assumption | 10-bit Arduino analog readings, 0–1023 |
| Validated board | Classic Arduino Nano (ATmega328P) |

Call `sync()` frequently from a short loop. Delays, slow serial writes, and
other lengthy work can make the sketch miss sampling slots. When a slot is
missed, PicoSound discards the partial window and keeps the last published
levels while it begins a fresh window. Actual cadence depends on the board
and the work the sketch does between calls.

The DSP engine is portable C++11 and the Arduino adapter uses the standard
`analogRead()` and `micros()` APIs. The package currently declares AVR
architecture support. Hardware validation covers the classic Nano.

## 🧩 Examples

| Sketch | What it shows |
| --- | --- |
| [BuildSmokeTest](examples/BuildSmokeTest/BuildSmokeTest.ino) | Checks that Arduino can discover and compile the public header. |
| [DirectRgb](examples/DirectRgb/DirectRgb.ino) | Sends measured band levels directly to the red, green, and blue PWM pins. |
| [DominantRgb](examples/DominantRgb/DominantRgb.ino) | Uses `dominant()` to emphasize the strongest bands without serial output. |
| [NanoValidation](examples/NanoValidation/NanoValidation.ino) | Displays the relative levels, reports measured amplitudes over serial, and offers a separate ADC timing build. |
| [WeightedDominantRgb](examples/WeightedDominantRgb/WeightedDominantRgb.ino) | Shows an application-defined rendering that keeps the strongest bands prominent and attenuates the others. |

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
The report covers executable lines under `src/`. The target enforces 100%
line coverage.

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
and the [DSP proof of concept](extras/poc/DSP_05_RGB_ThreeBands/DSP_05_RGB_ThreeBands.ino)
for `arduino:avr:nano:cpu=atmega328`.

## 📄 License and author

PicoSound is distributed under the [MIT License](LICENSE).

**MakersLLN** · [https://makerslln.be](https://makerslln.be) · [contact@makerslln.be](mailto:contact@makerslln.be)
