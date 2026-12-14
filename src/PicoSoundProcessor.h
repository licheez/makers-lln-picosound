/**
 * @file PicoSoundProcessor.h
 * @brief Declares the public interface for microphone analysis.
 */

#ifndef PICOSOUND_PROCESSOR_H
#define PICOSOUND_PROCESSOR_H

#include <stdint.h>

#include "PicoSoundTypes.h"
#include "detail/DspEngine.h"

namespace makerslln
{
    namespace picosound
    {
        /**
         * @brief Acquires microphone samples and publishes three-band sound levels.
         *
         * @details Call begin() to initialize the processor, then call sync()
         * repeatedly from the sketch loop to advance sampling and measurement.
         */
        class PicoSoundProcessor
        {
        public:
            /**
             * @brief Binds the processor to one analog input for its lifetime.
             * @param analogPin Arduino analog input connected to the microphone.
             * @note Hardware access starts in begin().
             */
            explicit PicoSoundProcessor(uint8_t analogPin);

            /**
             * @brief Initializes the sampling schedule, filters, and measurement state.
             * @param lowCutoffHz Lower cutoff frequency in hertz. Defaults to 340 Hz.
             * @param highCutoffHz Upper cutoff frequency in hertz. Defaults to 800 Hz.
             * @return nullptr on success, or a non-owning pointer to a static
             * English error message if the cutoffs are invalid.
             *
             * @details The cutoffs must satisfy
             * `0 < lowCutoffHz < highCutoffHz < sampleRate / 2` at the
             * nominal sample rate. Equal, infinite, and NaN cutoffs are rejected.
             * Validation precedes hardware access and any state change.
             * On failure, a previously initialized processor retains its
             * configuration, current window, and last published levels.
             * Each successful call starts with an empty window and zero levels.
             * The first sample is due one sampling interval after initialization.
             */
            const char* begin(float lowCutoffHz = 340.0f,
                              float highCutoffHz = 800.0f);

            /**
             * @brief Advances sampling and measurement without waiting for
             * the next sample or a complete window.
             * @return Sound levels by value. SoundLevels::updated is true
             * when this call publishes a complete window, even if its levels
             * are identical to the previous publication.
             *
             * @details Performs at most one synchronous analog read when a
             * sampling slot is due. A missed slot discards the incomplete
             * window and retains the last published levels.
             *
             * Before a successful begin(), returns four zero levels
             * with updated set to false without reading the clock or microphone.
             * After initialization, returns zero levels with updated set to
             * false until the first window is complete. Between publications,
             * returns the last complete levels with updated set to false.
             */
            SoundLevels sync();

        private:
            const uint8_t _analogPin; ///< Arduino analog input bound at construction.
            detail::DspEngine _engine; ///< Filter and measurement state.
            uint32_t _lastSlotUs; ///< Time of the last handled or skipped sampling slot.
            SoundLevels _lastLevels; ///< Most recent complete levels, with updated set to false.
            bool _initialized; ///< True after a successful call to begin().
        };
    }
}

#endif // PICOSOUND_PROCESSOR_H
