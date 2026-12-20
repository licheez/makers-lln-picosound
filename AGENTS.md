# AGENTS.md — MakersLLN PicoSound Processor

PicoSound Processor is a lightweight, portable Arduino library for educational
projects, including workshops for children learning electronics and programming.
Keep the public interface small enough for beginners to use in a sketch. The
classic Arduino Nano (ATmega328P) is the reference and validation board.
The library is intended to run on other compatible Arduino platforms.

## Development workflow

Inspect the CLion project before editing. First verify or set up CMake,
Arduino AVR for the classic Nano (ATmega328P), and native Google Test with
coverage. Use Arduino CLI for board builds. Follow the neighboring
`makers-lln-nays` repository for infrastructure and reuse MRW conventions
where useful, including `MAKERS_LLN_NATIVE_TESTS`. Keep host tests separate
from firmware.

Work one file at a time with Pierre. Discuss changes in French. Write English
Doxygen immediately for every new type, field, method and interface
declaration. After build setup, declare types, the public facade and internal
interfaces in that order. Then implement and test the DSP engine followed by
acquisition and orchestration. Report which builds and tests actually ran.

Use existing repository names where present. Suggested names are
`makers-lln-picosound` for the repository, `makerslln::picosound` for the
namespace and `PicoSoundProcessor` for the facade. Suggested files are
`PicoSoundTypes.h`, `PicoSoundProcessor.h` and `PicoSoundProcessor.cpp`. Use
C++11-compatible namespace syntax.

## V1 architecture and scope

- Keep the implementation simple, C++11-compatible and economical in CPU and RAM.
  Use fixed-size state, no dynamic allocation and minimal dependencies.
- The public facade owns microphone acquisition and coordinates sampling.
  Isolate Arduino headers, ADC access and clocks from the native DSP engine.
  The engine processes individual samples and measures amplitudes.
- Follow the NAYS convention with `src/infrastructure/ArduinoAdapter.h` and
  `ArduinoAdapter.cpp`. Put `micros()` and `analogRead()` in the
  `makerslln::infrastructure::arduino` namespace so native tests can supply
  simple test doubles. Use only the standard Arduino APIs for these operations.
  Leave the ADC prescaler at the Arduino core's setting and keep direct
  register access and architecture-specific adapters out of V1.
- V1 assumes that the Arduino core returns 10-bit ADC readings. Store raw
  readings as `uint16_t` in the range 0–1023. Keep the core's resolution
  setting and use the readings directly, without resolution conversion.
- Prefer portability and simplicity. Consider hardware-specific optimization
  only after measurements demonstrate that it is necessary.
- The application chooses whether to use measured or relative band levels and
  controls any additional thresholds, weights, visual effects and output
  devices. Keep LED control and serial reporting in examples.
- Beat analyzes changes in level over time. It belongs to a separate future
  library. Keep Beat and VolAnalyzer out of PicoSound V1 and its build.

## Public contract

- The explicit constructor takes one required analog pin of type `uint8_t`.
  Store it immutably. There is no default pin. Defer hardware access until
  `begin()` or later.
- `begin()` initializes filter coefficients, sampling state and measurement state.
  Only the two cutoffs are configurable. Defaults are 340 Hz and 800 Hz.
  Validate `0 < lowCutoff < highCutoff < sampleRate / 2` and follow project
  conventions for reporting invalid parameters.
- `sync()` advances acquisition and processing. When a sample is due, it may
  perform one synchronous `analogRead()`. It does not busy-wait for the next
  sampling time or wait for a complete window. It returns `SoundLevels` by value.

| Field | Type | Meaning |
| --- | --- | --- |
| `raw` | `uint8_t` | Peak-to-peak amplitude of the unfiltered input |
| `low` | `uint8_t` | Low-band peak-to-peak amplitude |
| `mid` | `uint8_t` | Mid-band peak-to-peak amplitude |
| `high` | `uint8_t` | High-band peak-to-peak amplitude |
| `updated` | `bool` | This call published a complete window |

Publish all four amplitudes together using one fixed linear scale, clamped
to 0–255. Measure `raw` independently. Band extrema can occur at different
times, so adding their amplitudes cannot recover `raw`.

Before the first complete window, return four zeros and `updated == false`.
Set `updated` to true on every publication, even when the four values are
unchanged. Between publications, return the last complete levels with
`updated == false`.

`SoundLevels::dominant() const` returns a `BandLevels` value with relative
`uint8_t` levels for `low`, `mid` and `high`. It uses the stored amplitudes
independently of `updated` and leaves them intact. It returns zeros when
`raw < 2` or the highest band level is zero. Each band tied for the maximum
maps to 255. Ratios up to 82% map to zero. The remaining range is scaled
linearly and rounded down using integer arithmetic. The thresholds are
private implementation constants. The application calls the method when
it needs relative levels. See
[`examples/DominantRgb/DominantRgb.ino`](examples/DominantRgb/DominantRgb.ino)
for a sketch that writes them to PWM after a completed window.

## DSP algorithm

The experimental V1 sampling target is 4,000 Hz with 128 samples per window.
This gives a 250 µs sampling interval and a nominal window duration of 32 ms.
Keep the parameters internal and derive the interval and Nyquist limit from
the sample rate in one place. Compute the filter coefficients at that rate.
The default cutoffs remain 340 Hz and 800 Hz. Prioritize a regular cadence
over the maximum achievable sampling rate.

Use two first-order IIR high-pass filters. Compute the coefficients once
per filter in floating point during initialization, using the configured
cutoff `fc` and sample rate `fs`.

```text
k = tan(pi * fc / fs)
a = (1 - k) / (1 + k)
b = 1 / (1 + k)
output = b * (input - previousInput) + a * previousOutput
```

Round `b` to Q14, retain the nearest value strictly between zero and one,
and derive `a = 2b - 1` from the quantized gain. This keeps both poles
strictly inside the unit circle. Near either end of the range, carry a signed
rounding correction to bound accumulated error. At 4,000 Hz the outermost
effective cutoffs are approximately 0.078 Hz and 1,999.922 Hz. The public
cutoff validation continues to accept the open interval between zero and
Nyquist. Sample processing uses centered ADC values with three fractional
bits and 32-bit filter products and accumulation.

Each filter has its own previous input and output. For each input sample,
apply the upper cutoff first.

```text
high      = upperHighPass(raw)
remainder = raw - high
mid       = lowerHighPass(remainder)
low       = remainder - mid
```

Track running minima and maxima independently for all four signals over
non-overlapping windows. Compute each amplitude as maximum minus minimum.
Reset only the window statistics and sample count at each boundary.
Preserve both filters' histories across windows. Publish the four
amplitudes with an integer conversion equivalent to truncating
`amplitudeInAdcCounts * 255 / 1023` and saturating at 255.

## Reference hardware and experimental evidence

Preserve the sketches in `extras/poc/` unchanged unless Pierre explicitly requests
an edit. Use them as regression references. The V1 contract above governs
the library architecture and output format.

### Three-band DSP

[`extras/poc/DSP_05_RGB_ThreeBands/DSP_05_RGB_ThreeBands.ino`](extras/poc/DSP_05_RGB_ThreeBands/DSP_05_RGB_ThreeBands.ino)
uses a MAX4466 on A0 and a common-cathode RGB LED with 220-ohm resistors.
Red uses D9, green D10 and blue D11.

- The original experimental configuration uses 6,250 Hz, a 160 µs sampling
  interval, 200 samples per 32 ms window, and cutoffs of 340 Hz and 800 Hz.
  The sketch sets an ADC prescaler of 64 through the ATmega328P ADC register,
  acquires at most one sample per loop, and timestamps it with the current
  `micros()` reading. These settings describe the prototype experiment.
- It reports Raw, Low, Mid and High amplitudes at 115200 baud. The LED
  lights only when raw amplitude exceeds 8 ADC counts. Low, mid and high
  drive red, green and blue respectively. Each band is divided by the
  strongest band. Ratios from 0.82 to 1 map linearly to PWM from 0 to 255.
  Lower ratios give zero. This was the basis for the integer relative
  transformation in `SoundLevels::dominant()`.
- The original hardware experiment gave convincing results with slightly
  underrepresented mids. A 1.4 mid-band weight was considered for the
  application and remains untested and absent from the sketch.
  The original sketch was lost. The reconstruction passed simulation
  and was used as the listening reference on the Nano. An instrumented
  copy reached approximately 4,842 Hz with the historical ADC prescaler.
- Pierre validated the musical response of the 4,000 Hz fixed-point
  prototype with the integer 82% relative mapping. The integrated Arduino
  example uses the same mapping and publishes through the three PWM pins
  without serial output.

### Beat response

[`extras/poc/Beat/Beat.ino`](extras/poc/Beat/Beat.ino) uses A1 via the external
`VolAnalyzer` dependency, red PWM output on D5 and serial plotting at
115200 baud. The source and wiring feeding A1 are undocumented. The
repository neither bundles `VolAnalyzer` nor specifies its version.

- The sketch calls `setVolK(5)`, `setTrsh(20)`, `setVolDt(10)`, `setAmpliK(31)`,
  `setWindow(20)`, `setVolMin(0)` and `setVolMax(255)`. It reads `getVol()`
  when `tick()` signals a new result.
- Initialize ambient level from the first volume. For each result, update
  `ambient += 0.01 * (volume - ambient)`. Subtract the truncated ambient
  estimate from the volume. For deviations strictly above 3, multiply
  the excess above 3 by 16, cap at 255 and keep the greater of this value
  and the current peak.
- Before handling a new volume result, check elapsed time using `millis()`.
  After at least 5 ms, subtract 12 from the peak with saturation at zero.
  Apply one step per eligible loop and use the current time as the next
  reference. The peak drives PWM.

The Beat experiment was validated on physical hardware and gave a convincing
visual response in a shop with 3D printers running.

## Verification

Use native Google Test and CTest with GCC, matching gcov and gcovr.
Require 100% coverage of executable lines, functions and branches in
instrumented code under `src/`. For each metric, check that the project
total is positive and the covered count equals the total exactly.

Keep the `src/` filter and use `--exclude-throw-branches` to omit only
exception paths marked by gcov. The Nano build disables C++ exceptions.
Use the raw diagnostic in the README to investigate changes in the
excluded branches. Keep `coverage.txt` and `coverage.json` for CI.

Cover startup, cutoff boundaries, constant input, synthetic tones, independent
raw extrema, linear scaling and saturation. Check the 127th, 128th and 129th
samples, identical consecutive windows and filter continuity. Exercise long
full-scale signals at extreme cutoffs and verify the integer relative mapping
against the validated formula over the full 8-bit domain. Use native test doubles
for sampling deadlines, late calls and 32-bit clock rollover. Report native
tests, AVR builds, simulation and physical measurements separately.

## Open V1 items

1. **Sampling schedule.** Use a provisional 20 µs tolerance for
   cooperative sampling with `micros()` and one synchronous read per due call.
   Skip missed slots without a burst of catch-up reads and handle 32-bit
   clock rollover. After a gap, retain the last published levels and start
   a new window with freshly seeded filter history and the same coefficients.
2. **Nano performance.** The 4,000 Hz target is nominal. Measurements of the
   integrated DSP show that relative mapping with two non-dominant bands
   above the threshold can miss one or more slots at a window boundary.
   Measure cadence and time available when adding NAYS and PicoSonic to
   the sketch. Send timing reports after acquisition completes.
