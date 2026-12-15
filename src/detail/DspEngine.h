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
            /** @brief Number of fractional bits in the engine's ADC units. */
            constexpr uint8_t ADC_FRACTION_BITS = 3;

            /** @brief Number of fixed-point units per ADC count. */
            constexpr uint16_t ADC_UNITS_PER_COUNT = 1U << ADC_FRACTION_BITS;

            /**
             * @brief Holds the peak-to-peak amplitudes of one complete window.
             *
             * @details Values are in fixed-point ADC units before scaling to
             * the public output range. One ADC count is ADC_UNITS_PER_COUNT units.
             */
            struct WindowAmplitudes
            {
                uint16_t raw; ///< Independently measured amplitude of the unfiltered input.
                uint16_t low; ///< Amplitude of the low-frequency band.
                uint16_t mid; ///< Amplitude of the mid-frequency band.
                uint16_t high; ///< Amplitude of the high-frequency band.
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
                    int16_t a; ///< Q14 feedback coefficient for the previous output.
                    int16_t b; ///< Q14 gain applied to the difference between consecutive inputs.
                    int16_t previousInput; ///< Most recent input in fixed-point ADC units.
                    int16_t previousOutput; ///< Most recent output in fixed-point ADC units.
                    int16_t roundingCorrection; ///< Signed rounding correction for the next accumulator.
                };

                /** @brief Running extrema for one signal in the current window. */
                struct Extrema
                {
                    int16_t minimum; ///< Smallest value observed in fixed-point ADC units.
                    int16_t maximum; ///< Largest value observed in fixed-point ADC units.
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
