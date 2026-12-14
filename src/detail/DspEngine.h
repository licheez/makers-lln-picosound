/**
 * @file DspEngine.h
 * @brief Declares the internal, hardware-independent DSP interface.
 */

#ifndef PICOSOUND_DETAIL_DSP_ENGINE_H
#define PICOSOUND_DETAIL_DSP_ENGINE_H

#include <stdint.h>

namespace makerslln
{
    namespace picosound
    {
        namespace detail
        {
            /**
             * @brief Holds the peak-to-peak amplitudes of one complete window.
             *
             * @details Values are in ADC counts before scaling to the public
             * output range. Filtered amplitudes may contain fractional counts.
             */
            struct WindowAmplitudes
            {
                float raw; ///< Independently measured amplitude of the unfiltered input.
                float low; ///< Amplitude of the low-frequency band.
                float mid; ///< Amplitude of the mid-frequency band.
                float high; ///< Amplitude of the high-frequency band.
            };

            /**
             * @brief Analyzes individual samples in non-overlapping windows.
             *
             * @details The caller supplies samples at the configured nominal
             * rate. The engine tracks extrema over each measurement window
             * and preserves filter history across ordinary window boundaries.
             */
            class DspEngine
            {
            public:
                /**
                 * @brief Computes filter coefficients and resets the filters
                 * and window state.
                 * @param lowCutoffHz Lower cutoff frequency in hertz.
                 * @param highCutoffHz Upper cutoff frequency in hertz.
                 * @pre The caller has validated
                 * `0 < lowCutoffHz < highCutoffHz < NYQUIST_HZ`.
                 * @note The first sample after reset seeds the filter
                 * histories and counts toward the first window.
                 */
                void reset(float lowCutoffHz, float highCutoffHz);

                /**
                 * @brief Discards the current window and filter history after a gap.
                 * @details Keeps the coefficients. The next sample seeds both
                 * filters and starts a fresh window.
                 * @pre Call reset() before restarting the engine.
                 */
                void restart();

                /**
                 * @brief Processes one raw sample and reports window completion.
                 * @param sample Unscaled ADC reading in the range [0, 1023].
                 * @param[out] amplitudes Peak-to-peak values written together
                 * when the sample completes a window. Unchanged otherwise.
                 * @return True when this sample completes the measurement
                 * window and writes the result. False otherwise.
                 * @pre Call reset() before submitting the first sample.
                 */
                bool pushSample(uint16_t sample, WindowAmplitudes& amplitudes);

            private:
                /** @brief Coefficients and history for one first-order high-pass filter. */
                struct HighPassState
                {
                    float a; ///< Feedback coefficient for the previous output.
                    float b; ///< Gain applied to the difference between consecutive inputs.
                    float previousInput; ///< Most recent input to this filter.
                    float previousOutput; ///< Most recent output from this filter.
                };

                /** @brief Running extrema for one signal in the current window. */
                struct Extrema
                {
                    float minimum; ///< Smallest value observed in the current window.
                    float maximum; ///< Largest value observed in the current window.
                };

                HighPassState _upperFilter; ///< Extracts the high band from the raw signal.
                HighPassState _lowerFilter; ///< Extracts the mid band from the remainder.

                Extrema _rawExtrema; ///< Extrema measured on the unfiltered input.
                Extrema _lowExtrema; ///< Extrema measured on the low-frequency band.
                Extrema _midExtrema; ///< Extrema measured on the mid-frequency band.
                Extrema _highExtrema; ///< Extrema measured on the high-frequency band.

                uint8_t _samplesInWindow; ///< Number of samples accumulated in the current window.
                bool _filtersPrimed; ///< True once the first sample after reset has seeded both filters.
            };
        }
    }
}

#endif // PICOSOUND_DETAIL_DSP_ENGINE_H
