/**
 * @file NanoValidation.ino
 * @brief Validates the three-band response and, in timing mode, ADC read cadence.
 *
 * Wire the MAX4466 output to A0. Connect the common-cathode RGB LED to GND
 * and its red, green, and blue channels to D9, D10, and D11 through individual
 * 220-ohm resistors. Open the serial monitor at 115200 baud.
 *
 * Visual mode uses the regular PicoSound library. To run timing mode, build
 * with PICOSOUND_MEASURE_ADC defined and use a temporary copy of the library
 * that omits src/infrastructure/ArduinoAdapter.cpp. This sketch supplies the
 * two adapter functions in that build.
 *
 * To rebuild timing mode from the repository root in PowerShell:
 * @code
 * $lib = 'build/nano-validation/library/PicoSound'
 * New-Item -ItemType Directory -Force "$lib/src/infrastructure" | Out-Null
 * Copy-Item -LiteralPath 'library.properties' -Destination $lib -Force
 * Get-ChildItem -LiteralPath src -File | Copy-Item -Destination "$lib/src" -Force
 * Copy-Item -LiteralPath 'src/detail' -Destination "$lib/src" -Recurse -Force
 * Copy-Item -LiteralPath 'src/infrastructure/ArduinoAdapter.h' -Destination "$lib/src/infrastructure" -Force
 * arduino-cli compile --fqbn arduino:avr:nano:cpu=atmega328 --library $lib --build-property 'compiler.cpp.extra_flags=-DPICOSOUND_MEASURE_ADC' --build-path build/nano-validation/timing examples/NanoValidation
 * @endcode
 */

#include <PicoSound.h>

#ifdef PICOSOUND_MEASURE_ADC
#include <infrastructure/ArduinoAdapter.h>
#endif

namespace
{
    constexpr uint8_t RED_PIN = 9;
    constexpr uint8_t GREEN_PIN = 10;
    constexpr uint8_t BLUE_PIN = 11;
    constexpr uint8_t MIN_RAW_LEVEL = 2; ///< Minimum published raw level for RGB output.

    makerslln::picosound::PicoSoundProcessor processor(A0);
    bool started = false;

    /**
     * @brief Maps amplitudes above 82% of the strongest band to PWM intensity.
     * @param amplitude Measured level of the band.
     * @param maximum Measured level of the strongest band.
     * @return PWM intensity clamped to 0–255 and rounded down.
     */
    uint8_t colorIntensity(uint8_t amplitude, uint8_t maximum)
    {
        if (maximum == 0)
            return 0;
        if (amplitude >= maximum)
            return 255;

        const int16_t excess = 50 * static_cast<int16_t>(amplitude) -
                               41 * static_cast<int16_t>(maximum);
        if (excess <= 0)
            return 0;

        // The signed difference fits in 16 bits, but the scaled numerator does not.
        const uint32_t numerator = 85UL * static_cast<uint16_t>(excess);
        const uint16_t denominator = 3U * maximum;
        return static_cast<uint8_t>(numerator / denominator);
    }

    /** @brief Sets RGB intensities relative to the strongest measured band. */
    void showBands(const makerslln::picosound::SoundLevels& levels)
    {
        const uint8_t strongest = max(levels.low, max(levels.mid, levels.high));
        if (levels.raw < MIN_RAW_LEVEL || strongest == 0)
        {
            analogWrite(RED_PIN, 0);
            analogWrite(GREEN_PIN, 0);
            analogWrite(BLUE_PIN, 0);
            return;
        }

        analogWrite(RED_PIN, colorIntensity(levels.low, strongest));
        analogWrite(GREEN_PIN, colorIntensity(levels.mid, strongest));
        analogWrite(BLUE_PIN, colorIntensity(levels.high, strongest));
    }

#ifdef PICOSOUND_MEASURE_ADC
    constexpr uint16_t INTERVALS_TO_MEASURE = 4000; ///< Number of start-to-start intervals to capture.
    bool hasPreviousStart = false;
    uint32_t previousStartUs = 0;
    uint16_t intervalCount = 0;
    uint32_t intervalSumUs = 0;
    uint32_t shortestIntervalUs = UINT32_MAX;
    uint32_t longestIntervalUs = 0;
    uint32_t longestReadUs = 0;
    bool timingReported = false;

    /** @brief Prints the timing summary once acquisition has stopped. */
    void reportTiming()
    {
        const float meanIntervalUs = static_cast<float>(intervalSumUs) / intervalCount;
        Serial.print(F("Intervals: "));
        Serial.println(intervalCount);
        Serial.print(F("Sample rate (Hz): "));
        Serial.println(1000000.0f / meanIntervalUs, 1);
        Serial.print(F("Mean interval (us): "));
        Serial.println(meanIntervalUs, 1);
        Serial.print(F("Min interval (us): "));
        Serial.println(shortestIntervalUs);
        Serial.print(F("Max interval (us): "));
        Serial.println(longestIntervalUs);
        Serial.print(F("Peak-to-peak jitter (us): "));
        Serial.println(longestIntervalUs - shortestIntervalUs);
        Serial.print(F("Longest analogRead (us): "));
        Serial.println(longestReadUs);
    }
#endif
}

#ifdef PICOSOUND_MEASURE_ADC
namespace makerslln
{
    namespace infrastructure
    {
        namespace arduino
        {
            uint32_t micros()
            {
                return ::micros();
            }

            uint16_t analogRead(uint8_t pin)
            {
                const uint32_t startUs = ::micros();
                const uint16_t sample = ::analogRead(pin);
                const uint32_t readUs = ::micros() - startUs;
                longestReadUs = max(longestReadUs, readUs);

                if (hasPreviousStart)
                {
                    const uint32_t elapsedUs = startUs - previousStartUs;
                    intervalSumUs += elapsedUs;
                    shortestIntervalUs = min(shortestIntervalUs, elapsedUs);
                    longestIntervalUs = max(longestIntervalUs, elapsedUs);
                    ++intervalCount;
                }
                previousStartUs = startUs;
                hasPreviousStart = true;
                return sample;
            }
        }
    }
}
#endif

/** @brief Sets up the validation hardware and starts the processor. */
void setup()
{
    Serial.begin(115200);
    pinMode(RED_PIN, OUTPUT);
    pinMode(GREEN_PIN, OUTPUT);
    pinMode(BLUE_PIN, OUTPUT);

    if (const char* error = processor.begin())
    {
        Serial.println(error);
        return;
    }
    started = true;
}

/** @brief Runs one processor step and handles the selected validation mode. */
void loop()
{
    if (!started)
        return;

#ifdef PICOSOUND_MEASURE_ADC
    if (intervalCount >= INTERVALS_TO_MEASURE)
    {
        if (!timingReported)
        {
            reportTiming();
            timingReported = true;
        }
        return;
    }
#endif

    const auto levels = processor.sync();
    if (!levels.updated)
        return;

    showBands(levels);

#ifndef PICOSOUND_MEASURE_ADC
    Serial.print(F("Raw:"));
    Serial.print(levels.raw);
    Serial.print(F("\tLow:"));
    Serial.print(levels.low);
    Serial.print(F("\tMid:"));
    Serial.print(levels.mid);
    Serial.print(F("\tHigh:"));
    Serial.println(levels.high);
#endif
}
