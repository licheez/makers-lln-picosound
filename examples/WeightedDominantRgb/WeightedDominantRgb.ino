/**
 * @file WeightedDominantRgb.ino
 * @brief Highlights the strongest sound bands and attenuates the others.
 *
 * Connect the MAX4466 output to A0. Connect the common-cathode RGB LED
 * to GND and its red, green, and blue channels to D9, D10, and D11
 * through one 220-ohm resistor per channel.
 */

#include <PicoSound.h>

using makerslln::picosound::PicoSoundProcessor;
using makerslln::picosound::SoundLevels;

namespace
{
    constexpr uint8_t RED_PIN = 9;
    constexpr uint8_t GREEN_PIN = 10;
    constexpr uint8_t BLUE_PIN = 11;
    constexpr uint8_t MIN_RAW_LEVEL = 3; ///< Minimum raw level required to light the LED.
    constexpr bool DOMINANT_FULL_POWER = false; ///< True for variant A, false for variant B.
    constexpr uint8_t NON_DOMINANT_SHIFT = 2; ///< Use 2 for division by four or 3 for division by eight.

    static_assert(NON_DOMINANT_SHIFT == 2 || NON_DOMINANT_SHIFT == 3,
                  "Choose division by four or division by eight.");

    PicoSoundProcessor dsp(A0);

    /**
     * @brief Selects the PWM intensity for one band.
     * @param level Published amplitude of the band.
     * @param dominant Highest published band amplitude.
     * @return Dominant or attenuated intensity according to the experiment settings.
     */
    uint8_t channelIntensity(uint8_t level, uint8_t dominant)
    {
        if (level == dominant)
            return DOMINANT_FULL_POWER ? UINT8_MAX : level;
        return level >> NON_DOMINANT_SHIFT;
    }
}

/** @brief Configures the RGB pins and starts the processor with default cutoffs. */
void setup()
{
    pinMode(RED_PIN, OUTPUT);
    pinMode(GREEN_PIN, OUTPUT);
    pinMode(BLUE_PIN, OUTPUT);
    dsp.begin();
}

/** @brief Updates the LED when the processor publishes a complete window. */
void loop()
{
    const SoundLevels sound = dsp.sync();
    if (!sound.updated)
        return;

    const uint8_t dominant = max(sound.low, max(sound.mid, sound.high));
    if (sound.raw < MIN_RAW_LEVEL || dominant == 0)
    {
        analogWrite(RED_PIN, 0);
        analogWrite(GREEN_PIN, 0);
        analogWrite(BLUE_PIN, 0);
        return;
    }

    analogWrite(RED_PIN, channelIntensity(sound.low, dominant));
    analogWrite(GREEN_PIN, channelIntensity(sound.mid, dominant));
    analogWrite(BLUE_PIN, channelIntensity(sound.high, dominant));
}
