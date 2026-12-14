#include <gtest/gtest.h>
#include <cmath>

#include "detail/DspEngine.h"
#include "detail/SamplingParameters.h"

using makerslln::picosound::detail::DspEngine;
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
        EXPECT_FLOAT_EQ(expected.raw, actual.raw);
        EXPECT_FLOAT_EQ(expected.low, actual.low);
        EXPECT_FLOAT_EQ(expected.mid, actual.mid);
        EXPECT_FLOAT_EQ(expected.high, actual.high);
    }
}

TEST(DspEngineTests, PublishesIdenticalWindowsWithoutChangingIncompleteResults)
{
    DspEngine engine;
    engine.reset(340.0f, 800.0f);
    const WindowAmplitudes sentinel{1.0f, 2.0f, 3.0f, 4.0f};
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
    EXPECT_FLOAT_EQ(1023.0f, amplitudes.raw);

    for (unsigned sample = 1; sample < WINDOW_SIZE; ++sample)
        ASSERT_FALSE(engine.pushSample(1023, amplitudes));

    ASSERT_TRUE(engine.pushSample(1023, amplitudes));
    EXPECT_FLOAT_EQ(0.0f, amplitudes.raw);
    EXPECT_GT(amplitudes.low, 0.0f);
    EXPECT_GT(amplitudes.mid, 0.0f);
    EXPECT_GT(amplitudes.high, 0.0f);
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
        EXPECT_FLOAT_EQ(1023.0f, amplitudes.raw);
        EXPECT_NEAR(remainder - mid, amplitudes.low, 0.001);
        EXPECT_NEAR(mid, amplitudes.mid, 0.001);
        EXPECT_NEAR(high, amplitudes.high, 0.001);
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

        const float levels[] = {amplitudes.low, amplitudes.mid, amplitudes.high};
        EXPECT_GT(levels[band], levels[(band + 1) % 3]);
        EXPECT_GT(levels[band], levels[(band + 2) % 3]);
    }
}
