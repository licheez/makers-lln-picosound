#include "PicoSoundTypes.h"

namespace
{
    constexpr uint8_t MIN_RAW_LEVEL = 2;
    constexpr int16_t RELATIVE_SCALE_PERCENT = 100;
    constexpr int16_t DOMINANCE_THRESHOLD_PERCENT = 82;

    /**
     * @brief Maps one band from the dominance threshold to full scale.
     * @param level Measured level of the band.
     * @param maximum Highest measured band level.
     * @return Relative level rounded down.
     * @pre maximum is positive and level does not exceed maximum.
     */
    uint8_t relativeLevel(const uint8_t level, const uint8_t maximum)
    {
        if (level == maximum)
            return UINT8_MAX;

        constexpr int16_t SCALE = RELATIVE_SCALE_PERCENT / 2;
        constexpr int16_t THRESHOLD = DOMINANCE_THRESHOLD_PERCENT / 2;
        const int16_t excess = SCALE * level - THRESHOLD * maximum;
        if (excess <= 0)
            return 0;

        // Reduce the common factor of three before multiplying. The numerator
        // can still exceed 16 bits even though the result is at most 255.
        constexpr uint32_t GAIN = UINT8_MAX / 3U;
        constexpr uint16_t SPAN = (SCALE - THRESHOLD) / 3U;
        const uint32_t numerator = GAIN * static_cast<uint16_t>(excess);
        const uint16_t denominator = SPAN * maximum;
        if (numerator <= UINT16_MAX)
            return static_cast<uint8_t>(static_cast<uint16_t>(numerator) / denominator);

        return static_cast<uint8_t>(numerator / denominator);
    }
}

namespace makerslln
{
    namespace picosound
    {
        BandLevels SoundLevels::dominant() const
        {
            if (raw < MIN_RAW_LEVEL)
                return {};

            const uint8_t lowerMaximum = low > mid ? low : mid;
            const uint8_t maximum = lowerMaximum > high ? lowerMaximum : high;
            if (maximum == 0)
                return {};

            return {relativeLevel(low, maximum),
                    relativeLevel(mid, maximum),
                    relativeLevel(high, maximum)};
        }
    }
}
