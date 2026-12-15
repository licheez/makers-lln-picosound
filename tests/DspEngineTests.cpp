#include <gtest/gtest.h>
#include <cmath>

#include "detail/DspEngine.h"
#include "detail/SamplingParameters.h"

using makerslln::picosound::detail::DspEngine;
using makerslln::picosound::detail::ADC_UNITS_PER_COUNT;
using makerslln::picosound::detail::NYQUIST_HZ;
using makerslln::picosound::detail::SAMPLE_RATE_HZ;
using makerslln::picosound::detail::WINDOW_SIZE;
using makerslln::picosound::detail::WindowAmplitudes;

namespace
{
    constexpr double PI = 3.14159265358979323846;

    /** @brief Checks all four amplitudes of a published or preserved result. */
    void expectAmplitudes(const WindowAmplitudes& actual, const WindowAmplitudes& expected)
    {
        EXPECT_EQ(expected.raw, actual.raw);
        EXPECT_EQ(expected.low, actual.low);
        EXPECT_EQ(expected.mid, actual.mid);
        EXPECT_EQ(expected.high, actual.high);
    }
}

TEST(DspEngineTests, PublishesIdenticalWindowsWithoutChangingIncompleteResults)
{
    DspEngine engine;
    engine.reset(340.0f, 800.0f);
    const WindowAmplitudes sentinel{1, 2, 3, 4};
    WindowAmplitudes amplitudes = sentinel;

    for (unsigned sample = 1; sample < WINDOW_SIZE; ++sample)
    {
        ASSERT_FALSE(engine.pushSample(512, amplitudes)) << "Sample " << sample;
        expectAmplitudes(amplitudes, sentinel);
    }

    ASSERT_TRUE(engine.pushSample(512, amplitudes));
    expectAmplitudes(amplitudes, {});

    for (unsigned sample = WINDOW_SIZE + 1; sample < 2 * WINDOW_SIZE; ++sample)
    {
        ASSERT_FALSE(engine.pushSample(512, amplitudes)) << "Sample " << sample;
        expectAmplitudes(amplitudes, {});
    }

    ASSERT_TRUE(engine.pushSample(512, amplitudes));
    expectAmplitudes(amplitudes, {});
}

TEST(DspEngineTests, PreservesFilterHistoryWhileResettingWindowExtrema)
{
    DspEngine engine;
    engine.reset(340.0f, 800.0f);
    WindowAmplitudes amplitudes{};

    for (unsigned sample = 1; sample < WINDOW_SIZE; ++sample)
        ASSERT_FALSE(engine.pushSample(0, amplitudes));

    ASSERT_TRUE(engine.pushSample(1023, amplitudes));
    EXPECT_EQ(1023 * ADC_UNITS_PER_COUNT, amplitudes.raw);

    for (unsigned sample = 1; sample < WINDOW_SIZE; ++sample)
        ASSERT_FALSE(engine.pushSample(1023, amplitudes));

    ASSERT_TRUE(engine.pushSample(1023, amplitudes));
    EXPECT_EQ(0, amplitudes.raw);
    EXPECT_GT(amplitudes.low, 0);
    EXPECT_GT(amplitudes.mid, 0);
    EXPECT_GT(amplitudes.high, 0);
}

TEST(DspEngineTests, ResetDiscardsPartialWindowAndFilterHistory)
{
    DspEngine engine;
    engine.reset(340.0f, 800.0f);
    WindowAmplitudes amplitudes{};
    ASSERT_FALSE(engine.pushSample(0, amplitudes));
    ASSERT_FALSE(engine.pushSample(1023, amplitudes));

    engine.reset(400.0f, 1200.0f);

    for (unsigned sample = 1; sample < WINDOW_SIZE; ++sample)
        ASSERT_FALSE(engine.pushSample(256, amplitudes)) << "Sample " << sample;

    ASSERT_TRUE(engine.pushSample(256, amplitudes));
    expectAmplitudes(amplitudes, {});
}

TEST(DspEngineTests, UsesConfiguredCutoffsForTheStepResponse)
{
    /** @brief A valid pair of cutoff frequencies for a step response check. */
    struct CutoffPair
    {
        float lowHz; ///< Lower cutoff in hertz.
        float highHz; ///< Upper cutoff in hertz.
    };

    const CutoffPair cutoffs[] = {
        {340.0f, 800.0f},
        {400.0f, 1200.0f},
        {1.0f, std::nextafter(NYQUIST_HZ, 0.0f)}
    };

    DspEngine engine;
    for (const auto& pair : cutoffs)
    {
        SCOPED_TRACE(::testing::Message() << pair.lowHz << " Hz / " << pair.highHz << " Hz");
        engine.reset(pair.lowHz, pair.highHz);
        WindowAmplitudes amplitudes{};

        for (unsigned sample = 1; sample < WINDOW_SIZE; ++sample)
            ASSERT_FALSE(engine.pushSample(0, amplitudes));

        ASSERT_TRUE(engine.pushSample(1023, amplitudes));

        // On this first step, each filter's previous output is zero.
        const double high = 1023.0 / (1.0 + std::tan(PI * pair.highHz / SAMPLE_RATE_HZ));
        const double remainder = 1023.0 - high;
        const double mid = remainder / (1.0 + std::tan(PI * pair.lowHz / SAMPLE_RATE_HZ));
        EXPECT_EQ(1023 * ADC_UNITS_PER_COUNT, amplitudes.raw);
        // The two stages each round a coefficient and an ADC-unit result.
        constexpr double TOLERANCE = 2.0; // Fixed-point units, or one quarter of an ADC count.
        EXPECT_NEAR((remainder - mid) * ADC_UNITS_PER_COUNT, amplitudes.low, TOLERANCE);
        EXPECT_NEAR(mid * ADC_UNITS_PER_COUNT, amplitudes.mid, TOLERANCE);
        EXPECT_NEAR(high * ADC_UNITS_PER_COUNT, amplitudes.high, TOLERANCE);
    }
}

TEST(DspEngineTests, SyntheticTonesDominateTheirExpectedBands)
{
    const double frequencies[] = {100.0, 500.0, 1500.0};
    DspEngine engine;

    for (unsigned band = 0; band < 3; ++band)
    {
        SCOPED_TRACE(frequencies[band]);
        engine.reset(340.0f, 800.0f);
        WindowAmplitudes amplitudes{};

        for (unsigned i = 0; i < 2 * WINDOW_SIZE; ++i)
        {
            const double angle = 2.0 * PI * frequencies[band] * i / SAMPLE_RATE_HZ;
            const auto sample = static_cast<uint16_t>(512.0 + 350.0 * std::sin(angle));
            const bool windowComplete = (i + 1) % WINDOW_SIZE == 0;
            ASSERT_EQ(windowComplete, engine.pushSample(sample, amplitudes));
        }

        const uint16_t levels[] = {amplitudes.low, amplitudes.mid, amplitudes.high};
        EXPECT_GT(levels[band], levels[(band + 1) % 3]);
        EXPECT_GT(levels[band], levels[(band + 2) % 3]);
    }
}

TEST(DspEngineTests, ExtremeCutoffsRemainBoundedAndSettleAfterAFullScaleAlternation)
{
    DspEngine engine;
    engine.reset(0.001f, std::nextafter(NYQUIST_HZ, 0.0f));
    WindowAmplitudes amplitudes{};

    for (unsigned window = 0; window < 128; ++window)
    {
        for (unsigned sample = 0; sample < WINDOW_SIZE; ++sample)
            ASSERT_EQ(sample + 1 == WINDOW_SIZE, engine.pushSample(sample % 2 ? 1023 : 0, amplitudes));

        EXPECT_EQ(1023 * ADC_UNITS_PER_COUNT, amplitudes.raw);
        EXPECT_LE(amplitudes.high, 1024 * ADC_UNITS_PER_COUNT);
        EXPECT_LE(amplitudes.mid, 1024 * ADC_UNITS_PER_COUNT);
        EXPECT_LE(amplitudes.low, 1024 * ADC_UNITS_PER_COUNT);
    }
    EXPECT_GT(amplitudes.high, 800 * ADC_UNITS_PER_COUNT);

    for (unsigned i = 0; i < 512u * WINDOW_SIZE; ++i)
        ASSERT_EQ((i + 1) % WINDOW_SIZE == 0, engine.pushSample(512, amplitudes));

    EXPECT_EQ(0, amplitudes.raw);
    EXPECT_LE(amplitudes.high, ADC_UNITS_PER_COUNT);
    EXPECT_LE(amplitudes.mid, ADC_UNITS_PER_COUNT);
    EXPECT_LE(amplitudes.low, ADC_UNITS_PER_COUNT);
}
