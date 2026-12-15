#include "DspEngine.h"

#include <math.h>

#include "SamplingParameters.h"

namespace
{
    constexpr float PI = 3.14159265358979323846f;
    constexpr uint8_t COEFFICIENT_BITS = 14;
    constexpr int16_t COEFFICIENT_SCALE = 1U << COEFFICIENT_BITS;
    constexpr int16_t HALF_COEFFICIENT_SCALE = COEFFICIENT_SCALE / 2;
    constexpr int16_t ROUNDING_CORRECTION_THRESHOLD = 7 * (COEFFICIENT_SCALE / 8);
    constexpr uint32_t SHIFT_BIAS = 1UL << 31;
}

namespace makerslln
{
    namespace picosound
    {
        namespace detail
        {
            void DspEngine::reset(float lowCutoffHz, float highCutoffHz)
            {
                const auto makeFilter = [](float cutoffHz) -> HighPassState
                {
                    const float anglePerHertz = PI / SAMPLE_RATE_HZ;
                    const bool upperHalf = cutoffHz > NYQUIST_HZ / 2;
                    const float angle = (upperHalf ? NYQUIST_HZ - cutoffHz : cutoffHz) * anglePerHertz;
                    const float k = tanf(angle);
                    // Above one quarter of the sample rate, use the complementary
                    // angle to keep tan() away from its singularity.
                    const float gain = (upperHalf ? k : 1.0f) / (1.0f + k);
                    int16_t b = static_cast<int16_t>(gain * COEFFICIENT_SCALE + 0.5f);
                    // The nearest interior value keeps the feedback pole strictly inside (-1, 1).
                    if (b == 0)
                        b = 1;
                    if (b == COEFFICIENT_SCALE)
                        b = COEFFICIENT_SCALE - 1;
                    const auto a = static_cast<int16_t>(2L * b - COEFFICIENT_SCALE);
                    return {a, b, 0, 0, 0};
                };

                _upperFilter = makeFilter(highCutoffHz);
                _lowerFilter = makeFilter(lowCutoffHz);
                restart();
            }

            void DspEngine::restart()
            {
                _upperFilter.previousOutput = 0;
                _lowerFilter.previousOutput = 0;
                _upperFilter.roundingCorrection = 0;
                _lowerFilter.roundingCorrection = 0;
                _samplesInWindow = 0;
                _filtersPrimed = false;
            }

            bool DspEngine::pushSample(uint16_t sample, WindowAmplitudes& amplitudes)
            {
                const int16_t raw = (static_cast<int16_t>(sample) - 512) *
                                    static_cast<int16_t>(ADC_UNITS_PER_COUNT);
                if (!_filtersPrimed)
                {
                    _upperFilter.previousInput = raw;
                    _lowerFilter.previousInput = raw;
                    _filtersPrimed = true;
                }

                const auto applyFilter = [](HighPassState& filter, int16_t input) -> int16_t
                {
                    // The first filter's remainder is bounded by twice the centered
                    // ADC range plus rounding error. Its differences fit in int16_t.
                    const int16_t difference = input - filter.previousInput;
                    const int32_t accumulator = static_cast<int32_t>(filter.b) * difference +
                                                static_cast<int32_t>(filter.a) * filter.previousOutput;
                    // Use an unsigned shift to round signed values portably.
                    uint32_t biased = static_cast<uint32_t>(accumulator) +
                                      SHIFT_BIAS + HALF_COEFFICIENT_SCALE;
                    if (filter.a > ROUNDING_CORRECTION_THRESHOLD ||
                        filter.a < -ROUNDING_CORRECTION_THRESHOLD)
                    {
                        biased += static_cast<uint32_t>(filter.roundingCorrection);
                        const int16_t residual = static_cast<int16_t>(biased & (COEFFICIENT_SCALE - 1)) -
                                                 HALF_COEFFICIENT_SCALE;
                        // Match the pole's sign so rounding error does not accumulate
                        // near either end of the Q14 coefficient range.
                        filter.roundingCorrection = filter.a < 0 ? -residual : residual;
                    }
                    const auto output = static_cast<int16_t>(
                        static_cast<int32_t>(biased >> COEFFICIENT_BITS) -
                        static_cast<int32_t>(SHIFT_BIAS >> COEFFICIENT_BITS));
                    filter.previousInput = input;
                    filter.previousOutput = output;
                    return output;
                };

                const int16_t high = applyFilter(_upperFilter, raw);
                const int16_t remainder = raw - high;
                const int16_t mid = applyFilter(_lowerFilter, remainder);
                const int16_t low = remainder - mid;

                if (_samplesInWindow == 0)
                {
                    _rawExtrema = {raw, raw};
                    _lowExtrema = {low, low};
                    _midExtrema = {mid, mid};
                    _highExtrema = {high, high};
                }
                else
                {
                    const auto updateExtrema = [](Extrema& extrema, int16_t value)
                    {
                        if (value < extrema.minimum)
                            extrema.minimum = value;
                        if (value > extrema.maximum)
                            extrema.maximum = value;
                    };

                    updateExtrema(_rawExtrema, raw);
                    updateExtrema(_lowExtrema, low);
                    updateExtrema(_midExtrema, mid);
                    updateExtrema(_highExtrema, high);
                }

                ++_samplesInWindow;
                if (_samplesInWindow < WINDOW_SIZE)
                    return false;

                amplitudes = {
                    static_cast<uint16_t>(static_cast<int32_t>(_rawExtrema.maximum) - _rawExtrema.minimum),
                    static_cast<uint16_t>(static_cast<int32_t>(_lowExtrema.maximum) - _lowExtrema.minimum),
                    static_cast<uint16_t>(static_cast<int32_t>(_midExtrema.maximum) - _midExtrema.minimum),
                    static_cast<uint16_t>(static_cast<int32_t>(_highExtrema.maximum) - _highExtrema.minimum)
                };
                _samplesInWindow = 0;
                return true;
            }
        }
    }
}
