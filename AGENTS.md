# AGENTS.md — MakersLLN PicoSound

## Project purpose

PicoSound (Pico Sound Processor) is a lightweight Arduino library for digital
sound processing. MakersLLN intends it for educational projects, including
those built by young beginners in electronics and programming.

## Reference hardware and experimental evidence

The reference board is the classic Arduino Nano with an ATmega328P.

The sketches in `poc/` are experimental references for future regression
tests. Preserve them as they are and modify them only on explicit request.
Their program structure is experimental. Library architecture remains open.

### Three-band DSP

[`poc/DSP_05_RGB_ThreeBands/DSP_05_RGB_ThreeBands.ino`](poc/DSP_05_RGB_ThreeBands/DSP_05_RGB_ThreeBands.ino)
uses a MAX4466 microphone module on A0 and a common-cathode RGB LED with
220-ohm resistors. Red is on D9, green on D10, and blue on D11.

- Nominal sampling is 6,250 Hz, with a 160 µs interval and an ADC prescaler
  of 64 configured through the ATmega328P ADC register. The loop acquires at
  most one sample per pass and timestamps each acquisition with the current
  `micros()` reading.
- Two first-order IIR high-pass filters use cutoff frequencies of 800 Hz and
  340 Hz. For each filter, `k = tan(pi * fc / fs)`,
  `a = (1 - k) / (1 + k)`, and `b = 1 / (1 + k)`.
  The recurrence is
  `output = b * (input - previousInput) + a * previousOutput`.
- The 800 Hz filter produces the high band from the raw signal. Subtract the
  high band from the raw signal and apply the 340 Hz filter to that remainder
  to obtain the mid band. Subtract the mid band from the remainder to obtain
  the low band. Filter state carries across measurement windows.
- Non-overlapping windows of 200 samples (nominally one result every 32 ms)
  produce peak-to-peak amplitudes for the raw signal and each band using
  running minima and maxima.
- The demo lights the LED only when raw amplitude exceeds 8 ADC counts.
  Low, mid, and high amplitudes drive red, green, and blue respectively.
  Each band is divided by the strongest band. Ratios above 0.82 are mapped
  linearly to PWM up to 255. The sketch also reports amplitudes over serial
  at 115200 baud.

The original experiment was very satisfactory on hardware, with slightly
underrepresented mids. A 1.4 mid-band weight was considered at the application
level. The current sketch has no such weighting. It was reconstructed after
the original was lost and verified in simulation. Hardware revalidation of
this reconstruction is pending.

### Beat response

[`poc/Beat/Beat.ino`](poc/Beat/Beat.ino) uses an analog input on A1 via the
external `VolAnalyzer` dependency, red PWM output on D5, and serial plotting
at 115200 baud. The sketch establishes the input pin but does not identify
the source or wiring feeding A1. The repository does not include
`VolAnalyzer` or specify its version.

- The sketch configures `VolAnalyzer` with `setVolK(5)`, `setTrsh(20)`,
  `setVolDt(10)`, `setAmpliK(31)`, `setWindow(20)`, `setVolMin(0)`, and
  `setVolMax(255)`. It reads `getVol()` when `tick()` signals a new result.
- Ambient level starts at the first reported volume and is updated per
  result with `ambient += 0.01 * (volume - ambient)`. The sketch subtracts
  the truncated ambient estimate from the current volume. For deviations
  strictly above 3, it multiplies the excess by 16, caps the intensity at
  255, and retains the greater of that intensity and the current peak.
- Before handling a new volume result, the loop uses `millis()` to subtract
  12 from the peak, saturating at zero, when at least 5 ms have elapsed.
  Each eligible loop applies one decay step and uses the current time as
  the next reference. The peak drives the PWM output.

The Beat experiment was validated on physical hardware. Its visual response
was convincing in a shop with 3D printers running.

## Agreed architectural guidelines

- Keep the design simple (KISS) and compatible with C++11.
- Keep RAM use and CPU cost low, with non-blocking operation.
- Separate digital algorithms from acquisition, clocks, and other hardware
  access so the algorithms can be tested natively.
- Provide a simple public API suitable for teaching.
- Keep the library independent of LEDs and other output devices.
- Aim for 100% executable-line test coverage. Verify hardware behavior on
  the reference board.

## Functional responsibilities

- **DSP** analyzes the frequency content of the signal.
- **Beat** analyzes the signal's changes in level over time.
- **Application** consumes results and chooses weights, colors, and visual
  effects or other forms of output.

## Open design decisions

Discuss class architecture and the public API before implementation.
Acquisition strategy, time handling (including late samples and clock
rollover), filter configuration, representation of results, and performance
optimizations remain open. The experimental parameters serve as regression
references and require discussion before adoption as library defaults.

## Development environment

Use CLion, CMake, Google Test, and Arduino CLI. The neighboring
`makers-lln-nays` repository is the reference for development infrastructure.
