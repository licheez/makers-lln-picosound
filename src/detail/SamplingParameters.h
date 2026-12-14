/**
 * @file SamplingParameters.h
 * @brief Defines the experimental V1 sampling parameters shared by the facade and DSP.
 */

#ifndef PICOSOUND_DETAIL_SAMPLING_PARAMETERS_H
#define PICOSOUND_DETAIL_SAMPLING_PARAMETERS_H

#include <stdint.h>

namespace makerslln
{
    namespace picosound
    {
        namespace detail
        {
            constexpr uint32_t SAMPLE_RATE_HZ = 4000; ///< Nominal number of samples per second.
            constexpr uint32_t SAMPLE_INTERVAL_US = 1000000UL / SAMPLE_RATE_HZ; ///< Time between slots.
            constexpr float NYQUIST_HZ = SAMPLE_RATE_HZ / 2.0f; ///< Exclusive upper cutoff limit.
            constexpr uint8_t WINDOW_SIZE{128}; ///< Number of samples in a measurement window.
            constexpr uint32_t MAX_SAMPLE_LATENESS_US = 20; ///< Provisional tolerance after a slot starts.

            static_assert(1000000UL % SAMPLE_RATE_HZ == 0,
                          "The sampling interval must be a whole number of microseconds.");
            static_assert(MAX_SAMPLE_LATENESS_US < SAMPLE_INTERVAL_US,
                          "Sample lateness must be shorter than a sampling interval.");
        }
    }
}

#endif // PICOSOUND_DETAIL_SAMPLING_PARAMETERS_H
