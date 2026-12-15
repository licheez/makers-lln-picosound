/**
 * @file PicoSoundTypes.h
 * @brief Defines the public sound measurement and relative band levels.
 */

#ifndef PICOSOUND_TYPES_H
#define PICOSOUND_TYPES_H

#include <stdint.h>

namespace makerslln
{
    namespace picosound
    {
        /** @brief Holds the relative band levels returned by SoundLevels::dominant(). */
        struct BandLevels
        {
            uint8_t low; ///< Relative low-frequency band level on the 0–255 scale.
            uint8_t mid; ///< Relative mid-frequency band level on the 0–255 scale.
            uint8_t high; ///< Relative high-frequency band level on the 0–255 scale.
        };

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

            /**
             * @brief Maps the measured bands to levels relative to the strongest band.
             * @return Three relative levels on the 0–255 scale.
             *
             * @details Returns zero levels when raw is below 2 or all three bands
             * are zero. Otherwise, each band at the maximum maps to 255.
             * Ratios up to 82% map to zero. The remaining range is mapped
             * linearly and rounded down. The calculation uses the stored
             * amplitudes independently of updated and leaves the measurement intact.
             */
            BandLevels dominant() const;
        };
    }
}

#endif // PICOSOUND_TYPES_H
