#include <gtest/gtest.h>

#include "PicoSoundTypes.h"

using makerslln::picosound::BandLevels;
using makerslln::picosound::SoundLevels;

namespace
{
    /** @brief Checks all three levels of a dominant-band result. */
    void expectBands(const BandLevels levels, const int low, const int mid, const int high)
    {
        EXPECT_EQ(low, levels.low);
        EXPECT_EQ(mid, levels.mid);
        EXPECT_EQ(high, levels.high);
    }

    /**
     * @brief Computes a band level using the integer formula from the validated sketch.
     * @pre maximum is positive and amplitude does not exceed maximum.
     */
    uint8_t experimentalLevel(const int amplitude, const int maximum)
    {
        const int numerator = 85 * (50 * amplitude - 41 * maximum);
        return numerator > 0 ? static_cast<uint8_t>(numerator / (3 * maximum)) : 0;
    }
}

TEST(SoundLevelsTests, SuppressesSilenceAndAcceptsTheMinimumRawLevel)
{
    for (const uint8_t raw : {uint8_t{0}, uint8_t{1}})
        expectBands(SoundLevels{raw, 100, 100, 100, true}.dominant(), 0, 0, 0);

    expectBands(SoundLevels{2, 0, 0, 0, true}.dominant(), 0, 0, 0);
    expectBands(SoundLevels{2, 81, 82, 100, true}.dominant(), 0, 0, 255);
    expectBands(SoundLevels{2, 83, 91, 100, true}.dominant(), 14, 127, 255);
}

TEST(SoundLevelsTests, PreservesEveryEqualMaximumAndLeavesTheMeasurementIntact)
{
    const SoundLevels sound{2, 100, 100, 91, false};

    expectBands(sound.dominant(), 255, 255, 127);
    expectBands(sound.dominant(), 255, 255, 127);
    EXPECT_EQ(2, sound.raw);
    EXPECT_EQ(100, sound.low);
    EXPECT_EQ(100, sound.mid);
    EXPECT_EQ(91, sound.high);
    EXPECT_FALSE(sound.updated);

    expectBands(SoundLevels{2, 255, 255, 255, true}.dominant(), 255, 255, 255);
}

TEST(SoundLevelsTests, MatchesTheValidatedFormulaForEveryAmplitudeAndMaximum)
{
    for (int maximum = 1; maximum <= UINT8_MAX; ++maximum)
    {
        for (int amplitude = 0; amplitude <= maximum; ++amplitude)
        {
            SCOPED_TRACE(::testing::Message() << amplitude << " / " << maximum);
            const auto peak = static_cast<uint8_t>(maximum);
            const auto band = static_cast<uint8_t>(amplitude);
            const auto expected = experimentalLevel(amplitude, maximum);

            expectBands(SoundLevels{2, band, peak, 0, true}.dominant(), expected, 255, 0);
            expectBands(SoundLevels{2, 0, band, peak, true}.dominant(), 0, expected, 255);
            expectBands(SoundLevels{2, peak, 0, band, true}.dominant(), 255, 0, expected);
        }
    }
}
