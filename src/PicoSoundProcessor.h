/**
 * @file PicoSoundProcessor.h
 * @brief Declares the public interface for microphone analysis.
 */

#ifndef PICOSOUND_PROCESSOR_H
#define PICOSOUND_PROCESSOR_H

#include <stdint.h>

#include "PicoSoundTypes.h"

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
             * @brief Initializes acquisition, filters, and measurement state.
             * @param lowCutoffHz Lower cutoff frequency in hertz. Defaults to 340 Hz.
             * @param highCutoffHz Upper cutoff frequency in hertz. Defaults to 800 Hz.
             * @return nullptr on success, or a non-owning pointer to a static
             * English error message if the cutoffs are invalid.
             *
             * @details The cutoffs must satisfy
             * `0 < lowCutoffHz < highCutoffHz < 3125` at the nominal sample
             * rate of 6250 Hz. Equal, infinite, and NaN cutoffs are rejected.
             * Validation precedes hardware access and any state change.
             * On failure, a previously initialized processor retains its
             * configuration, current window, and last published levels.
             * Each successful call starts with an empty window and zero levels.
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
             * @details Before a successful begin(), returns four zero levels
             * with updated set to false without reading the clock or microphone.
             * After initialization, returns zero levels with updated set to
             * false until the first window is complete. Between publications,
             * returns the last complete levels with updated set to false.
             */
            SoundLevels sync();

        private:
            const uint8_t _analogPin; ///< Arduino analog input bound at construction.
        };
    }
}

#endif // PICOSOUND_PROCESSOR_H
