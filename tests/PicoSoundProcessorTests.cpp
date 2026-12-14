#include <gtest/gtest.h>
#include <cmath>
#include <limits>

#include "PicoSound.h"
#include "detail/SamplingParameters.h"
#include "infrastructure/ArduinoAdapter.h"

using makerslln::picosound::PicoSoundProcessor;
using makerslln::picosound::SoundLevels;
using makerslln::picosound::detail::MAX_SAMPLE_LATENESS_US;
using makerslln::picosound::detail::NYQUIST_HZ;
using makerslln::picosound::detail::SAMPLE_INTERVAL_US;
using makerslln::picosound::detail::WINDOW_SIZE;

namespace
{
    constexpr uint8_t MICROPHONE_PIN = 14; ///< Analog pin passed to the test adapter.

    uint32_t clockUs; ///< Current value returned by the fake clock.
    unsigned clockReads; ///< Number of reads of the fake clock.
    uint16_t inputSample; ///< Value returned by the next analog read.
    unsigned sampleReads; ///< Number of reads of the analog input.
    uint8_t lastAnalogPin; ///< Pin used for the most recent analog read.

    /** @brief Exercises the public processor with a controlled clock and analog input. */
    class PicoSoundProcessorTests : public ::testing::Test
    {
    protected:
        PicoSoundProcessor processor{MICROPHONE_PIN}; ///< Processor bound to the fake adapter.

        /** @brief Clears the test adapter before each test. */
        void SetUp() override
        {
            clockUs = 0;
            clockReads = 0;
            inputSample = 0;
            sampleReads = 0;
            lastAnalogPin = 0;
        }

        /**
         * @brief Advances the fake clock by one interval and supplies one sample.
         * @param sample Value to supply on the next analog read.
         * @return Levels returned by the processor.
         */
        SoundLevels syncWithSample(uint16_t sample)
        {
            clockUs += SAMPLE_INTERVAL_US;
            inputSample = sample;
            return processor.sync();
        }
    };

    /** @brief Checks whether the processor returned empty, unpublished levels. */
    void expectEmpty(const SoundLevels& levels)
    {
        EXPECT_EQ(0, levels.raw);
        EXPECT_EQ(0, levels.low);
        EXPECT_EQ(0, levels.mid);
        EXPECT_EQ(0, levels.high);
        EXPECT_FALSE(levels.updated);
    }
}

namespace makerslln
{
    namespace infrastructure
    {
        namespace arduino
        {
            uint32_t micros()
            {
                ++clockReads;
                return clockUs;
            }

            uint16_t analogRead(uint8_t pin)
            {
                ++sampleReads;
                lastAnalogPin = pin;
                return inputSample;
            }
        }
    }
}

TEST_F(PicoSoundProcessorTests, FailedBeginKeepsAnUninitializedProcessorIdle)
{
    PicoSoundProcessor uninitialized(MICROPHONE_PIN);
    expectEmpty(uninitialized.sync());

    EXPECT_NE(nullptr, processor.begin(0.0f, 800.0f));
    EXPECT_NE(nullptr, processor.begin(-1.0f, 800.0f));
    EXPECT_NE(nullptr, processor.begin(800.0f, 800.0f));
    EXPECT_NE(nullptr, processor.begin(801.0f, 800.0f));
    EXPECT_NE(nullptr, processor.begin(340.0f, NYQUIST_HZ));
    EXPECT_NE(nullptr, processor.begin(340.0f, std::numeric_limits<float>::infinity()));
    EXPECT_NE(nullptr, processor.begin(std::numeric_limits<float>::quiet_NaN(), 800.0f));
    EXPECT_NE(nullptr, processor.begin(340.0f, std::numeric_limits<float>::quiet_NaN()));

    expectEmpty(processor.sync());
    EXPECT_EQ(0u, clockReads);
    EXPECT_EQ(0u, sampleReads);
}

TEST_F(PicoSoundProcessorTests, ReadsAtTheDeadlineAcrossMicrosRollover)
{
    clockUs = UINT32_MAX - SAMPLE_INTERVAL_US / 2;
    ASSERT_EQ(nullptr, processor.begin(340.0f, std::nextafter(NYQUIST_HZ, 0.0f)));
    EXPECT_EQ(0u, sampleReads);

    clockUs += SAMPLE_INTERVAL_US - 1;
    expectEmpty(processor.sync());
    EXPECT_EQ(0u, sampleReads);

    ++clockUs;
    expectEmpty(processor.sync());
    EXPECT_EQ(1u, sampleReads);
    EXPECT_EQ(MICROPHONE_PIN, lastAnalogPin);

    expectEmpty(processor.sync());
    EXPECT_EQ(1u, sampleReads);
}

TEST_F(PicoSoundProcessorTests, ToleratedLatenessPreservesTheScheduledPhase)
{
    ASSERT_EQ(nullptr, processor.begin());
    clockUs = SAMPLE_INTERVAL_US + MAX_SAMPLE_LATENESS_US;
    expectEmpty(processor.sync());
    EXPECT_EQ(1u, sampleReads);

    clockUs = 2 * SAMPLE_INTERVAL_US - 1;
    expectEmpty(processor.sync());
    EXPECT_EQ(1u, sampleReads);

    ++clockUs;
    expectEmpty(processor.sync());
    EXPECT_EQ(2u, sampleReads);
}

TEST_F(PicoSoundProcessorTests, PublishesAtTheWindowBoundaryEvenForIdenticalLevels)
{
    ASSERT_EQ(nullptr, processor.begin());
    for (unsigned window = 0; window < 2; ++window)
    {
        for (unsigned sample = 1; sample < WINDOW_SIZE; ++sample)
            expectEmpty(syncWithSample(512));

        auto levels = syncWithSample(512);
        EXPECT_TRUE(levels.updated);
        levels.updated = false;
        expectEmpty(levels);
        expectEmpty(processor.sync());
    }
    EXPECT_EQ(2u * WINDOW_SIZE, sampleReads);
}

TEST_F(PicoSoundProcessorTests, ScalesAmplitudesAndCapsBandsAboveAdcFullScale)
{
    ASSERT_EQ(nullptr, processor.begin());
    for (unsigned sample = 0; sample < WINDOW_SIZE - 1u; ++sample)
        EXPECT_FALSE(syncWithSample(0).updated);

    const auto halfScale = syncWithSample(512);
    ASSERT_TRUE(halfScale.updated);
    EXPECT_EQ(127, halfScale.raw);
    EXPECT_GT(halfScale.high, halfScale.mid);
    EXPECT_GT(halfScale.mid, halfScale.low);

    ASSERT_EQ(nullptr, processor.begin());
    for (unsigned sample = 0; sample < WINDOW_SIZE - 1u; ++sample)
        EXPECT_FALSE(syncWithSample(sample >= WINDOW_SIZE / 2 ? 1023 : 0).updated);

    const auto fullScale = syncWithSample(0);
    EXPECT_TRUE(fullScale.updated);
    EXPECT_EQ(255, fullScale.raw);
    EXPECT_EQ(255, fullScale.high);
}

TEST_F(PicoSoundProcessorTests, InvalidReinitializationPreservesTheCurrentWindow)
{
    ASSERT_EQ(nullptr, processor.begin());
    EXPECT_FALSE(syncWithSample(0).updated);
    const unsigned readsBeforeFailure = clockReads;
    EXPECT_NE(nullptr, processor.begin(340.0f, NYQUIST_HZ));
    EXPECT_EQ(readsBeforeFailure, clockReads);
    EXPECT_EQ(1u, sampleReads);

    for (unsigned sample = 1; sample < WINDOW_SIZE - 1u; ++sample)
        EXPECT_FALSE(syncWithSample(512).updated);

    const auto completed = syncWithSample(512);
    ASSERT_TRUE(completed.updated);
    EXPECT_EQ(127, completed.raw);

    ASSERT_EQ(nullptr, processor.begin());
    expectEmpty(processor.sync());
}

TEST_F(PicoSoundProcessorTests, LateSlotDiscardsThePartialWindowWithoutReading)
{
    ASSERT_EQ(nullptr, processor.begin());
    EXPECT_FALSE(syncWithSample(0).updated);

    clockUs += SAMPLE_INTERVAL_US + MAX_SAMPLE_LATENESS_US + 1;
    expectEmpty(processor.sync());
    EXPECT_EQ(1u, sampleReads);
    expectEmpty(processor.sync());
    EXPECT_EQ(1u, sampleReads);

    clockUs += SAMPLE_INTERVAL_US - MAX_SAMPLE_LATENESS_US - 1;
    inputSample = 512;
    expectEmpty(processor.sync());
    EXPECT_EQ(2u, sampleReads);

    for (unsigned sample = 2; sample < WINDOW_SIZE; ++sample)
        expectEmpty(syncWithSample(512));

    const auto completed = syncWithSample(512);
    EXPECT_TRUE(completed.updated);
    EXPECT_EQ(0, completed.raw);
    EXPECT_EQ(0, completed.low);
    EXPECT_EQ(0, completed.mid);
    EXPECT_EQ(0, completed.high);
}

TEST_F(PicoSoundProcessorTests, MissedSlotsKeepPublishedLevelsUntilANewWindowCompletes)
{
    ASSERT_EQ(nullptr, processor.begin());
    for (unsigned sample = 1; sample < WINDOW_SIZE; ++sample)
        EXPECT_FALSE(syncWithSample(0).updated);

    ASSERT_TRUE(syncWithSample(1023).updated);
    EXPECT_FALSE(syncWithSample(0).updated);
    const unsigned readsBeforeGap = sampleReads;

    clockUs += 3 * SAMPLE_INTERVAL_US + MAX_SAMPLE_LATENESS_US;
    inputSample = 512;
    const auto recovered = processor.sync();
    EXPECT_FALSE(recovered.updated);
    EXPECT_EQ(255, recovered.raw);
    EXPECT_EQ(readsBeforeGap + 1, sampleReads);
    EXPECT_FALSE(processor.sync().updated);
    EXPECT_EQ(readsBeforeGap + 1, sampleReads);

    for (unsigned sample = 2; sample < WINDOW_SIZE; ++sample)
    {
        const auto levels = syncWithSample(512);
        EXPECT_EQ(255, levels.raw);
        EXPECT_FALSE(levels.updated);
    }

    const auto completed = syncWithSample(512);
    EXPECT_TRUE(completed.updated);
    EXPECT_EQ(0, completed.raw);
    EXPECT_EQ(0, completed.low);
    EXPECT_EQ(0, completed.mid);
    EXPECT_EQ(0, completed.high);
}
