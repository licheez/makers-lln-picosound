/**
 * @file PicoSoundTypes.h
 * @brief Defines the public sound measurement type.
 */

#ifndef PICOSOUND_TYPES_H
#define PICOSOUND_TYPES_H

#include <stdint.h>

namespace makerslln
{
    namespace picosound
    {
        /**
         * @brief Holds the peak-to-peak amplitudes returned by a call to sync().
         *
         * @details All four amplitudes use the same fixed linear scale and
         * are clamped to 0–255. The raw amplitude is measured independently
         * because the band extrema can occur at different times.
         *
         * Before the first complete window, sync() returns zero amplitudes
         * with updated set to false. Between publications, it returns the
         * last complete levels with updated set to false. Every publication
         * sets updated to true, even when the amplitudes are unchanged.
         */
        struct SoundLevels
        {
            uint8_t raw; ///< Peak-to-peak amplitude of the unfiltered input.
            uint8_t low; ///< Peak-to-peak amplitude of the low-frequency band.
            uint8_t mid; ///< Peak-to-peak amplitude of the mid-frequency band.
            uint8_t high; ///< Peak-to-peak amplitude of the high-frequency band.
            bool updated; ///< True when this call to sync() published a complete window.
        };
    }
}

#endif // PICOSOUND_TYPES_H
