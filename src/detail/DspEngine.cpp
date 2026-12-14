#include "DspEngine.h"

#include <math.h>

namespace
{
    constexpr float SAMPLE_RATE_HZ = 6250.0f;
    constexpr float PI = 3.14159265358979323846f;
    constexpr uint8_t WINDOW_SIZE = 200;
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
                    const float k = tanf(cutoffHz * (PI / SAMPLE_RATE_HZ));
                    const float denominator = 1.0f + k;
                    return {(1.0f - k) / denominator, 1.0f / denominator, 0.0f, 0.0f};
                };

                _upperFilter = makeFilter(highCutoffHz);
                _lowerFilter = makeFilter(lowCutoffHz);
                _rawExtrema = {};
                _lowExtrema = {};
                _midExtrema = {};
                _highExtrema = {};
                _samplesInWindow = 0;
                _filtersPrimed = false;
            }

            bool DspEngine::pushSample(uint16_t sample, WindowAmplitudes& amplitudes)
            {
                const float raw = static_cast<float>(sample);
                if (!_filtersPrimed)
                {
                    _upperFilter.previousInput = raw;
                    _lowerFilter.previousInput = raw;
                    _filtersPrimed = true;
                }

                const auto applyFilter = [](HighPassState& filter, float input) -> float
                {
                    const float output = filter.b * (input - filter.previousInput) +
                                         filter.a * filter.previousOutput;
                    filter.previousInput = input;
                    filter.previousOutput = output;
                    return output;
                };

                const float high = applyFilter(_upperFilter, raw);
                const float remainder = raw - high;
                const float mid = applyFilter(_lowerFilter, remainder);
                const float low = remainder - mid;

                if (_samplesInWindow == 0)
                {
                    _rawExtrema = {raw, raw};
                    _lowExtrema = {low, low};
                    _midExtrema = {mid, mid};
                    _highExtrema = {high, high};
                }
                else
                {
                    const auto updateExtrema = [](Extrema& extrema, float value)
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
                    _rawExtrema.maximum - _rawExtrema.minimum,
                    _lowExtrema.maximum - _lowExtrema.minimum,
                    _midExtrema.maximum - _midExtrema.minimum,
                    _highExtrema.maximum - _highExtrema.minimum
                };
                _samplesInWindow = 0;
                return true;
            }
        }
    }
}
