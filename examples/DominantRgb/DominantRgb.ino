/**
 * @file DominantRgb.ino
 * @brief Displays the dominant PicoSound bands on a common-cathode RGB LED.
 *
 * Connect the MAX4466 output to A0. Connect the LED cathode to GND and
 * red, green, and blue to D9, D10, and D11 through one 220-ohm resistor
 * per channel.
 */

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
