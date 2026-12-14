# AGENTS.md — MakersLLN PicoSound Processor

PicoSound Processor is a lightweight Arduino library for educational projects,
including workshops for children learning electronics and programming. Keep
the public interface small enough for beginners to use in a sketch.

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
- The application chooses thresholds, weights, colors, visual effects and output
  devices. Keep LED control and serial reporting in examples.
- Beat analyzes changes in level over time. It belongs to a separate future
  library. Keep Beat and VolAnalyzer out of PicoSound V1 and its build.

## Public contract

- The explicit constructor takes one required analog pin of type `uint8_t`.
  Store it immutably. There is no default pin. Defer hardware access to `begin()`.
- `begin()` initializes hardware, filter coefficients and measurement state.
  Only the two cutoffs are configurable. Defaults are 340 Hz and 800 Hz.
  Validate `0 < lowCutoff < highCutoff < sampleRate / 2` and follow project
  conventions for reporting invalid parameters.
- `sync()` advances acquisition and processing without waiting for the next
  sample or a complete window. It returns `SoundLevels` by value.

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

## DSP algorithm

Keep the nominal sample rate (6,250 Hz), sample interval (160 µs), ADC
prescaler (64) and window size (200 samples) internal to V1. A window spans
32 ms at the nominal rate.

Use two first-order IIR high-pass filters. Compute the following coefficients
once per filter during initialization, using its configured cutoff `fc` and
the sample rate `fs`.

```text
k = tan(pi * fc / fs)
a = (1 - k) / (1 + k)
b = 1 / (1 + k)
output = b * (input - previousInput) + a * previousOutput
```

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
Preserve both filters' histories across windows.

## Reference hardware and experimental evidence

Preserve the sketches in `poc/` unchanged unless Pierre explicitly requests
an edit. Use them as regression references. The V1 contract above governs
the library architecture and output format.

### Three-band DSP

[`poc/DSP_05_RGB_ThreeBands/DSP_05_RGB_ThreeBands.ino`](poc/DSP_05_RGB_ThreeBands/DSP_05_RGB_ThreeBands.ino)
uses a MAX4466 on A0 and a common-cathode RGB LED with 220-ohm resistors.
Red uses D9, green D10 and blue D11.

- The sketch uses the V1 nominal parameters and default cutoffs above.
  It sets the ADC prescaler through the ATmega328P ADC register, acquires
  at most one sample per loop and timestamps it with the current `micros()`
  reading. This documents the prototype's scheduling behavior only.
- It reports Raw, Low, Mid and High amplitudes at 115200 baud. The LED
  lights only when raw amplitude exceeds 8 ADC counts. Low, mid and high
  drive red, green and blue respectively. Each band is divided by the
  strongest band. Ratios from 0.82 to 1 map linearly to PWM from 0 to 255.
  Lower ratios give zero. This relative mapping belongs to the application.
- The original hardware experiment gave convincing results with slightly
  underrepresented mids. A 1.4 mid-band weight was considered for the
  application and remains untested and absent from the sketch.
  The original sketch was lost. The reconstruction passed simulation
  and still needs hardware revalidation.

### Beat response

[`poc/Beat/Beat.ino`](poc/Beat/Beat.ino) uses A1 via the external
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

Aim for 100% executable-line coverage with native Google Test. Cover startup,
cutoff boundaries, constant input, synthetic tones, independent raw extrema,
linear scaling and saturation. Check the 199th, 200th and 201st samples,
identical consecutive windows and filter continuity. Test late calls and
clock rollover once the scheduling policy is chosen. Report native tests,
AVR builds, simulation and physical measurements separately.

## Three open V1 items

1. **Conversion factor.** Use actual serial measurements of Raw, Low, Mid
   and High to select a common scale. The prototype's relative RGB mapping
   provides no absolute calibration.
2. **Sampling schedule.** Choose a nonblocking acquisition strategy,
   including how to handle late samples and clock rollover. Avoid busy waiting.
3. **Nano performance.** Measure actual cadence, jitter and coexistence
   with other Arduino work on the classic Nano. Verify the reconstructed
   reference sketch on hardware before treating it as a hardware baseline.
