#include "PicoSoundProcessor.h"

#include "detail/SamplingParameters.h"
#include "infrastructure/ArduinoAdapter.h"

namespace
{
    namespace arduino = makerslln::infrastructure::arduino;
    namespace sampling = makerslln::picosound::detail;

    /**
     * @brief Converts an amplitude from ADC counts to the V1 output scale.
     * @param amplitude Peak-to-peak amplitude in fixed-point ADC units.
     * @return Amplitude on the 0–255 scale, truncated and capped at 255.
     */
    uint8_t scaleAmplitude(const uint16_t amplitude)
    {
        constexpr uint16_t FULL_SCALE = 1023U * sampling::ADC_UNITS_PER_COUNT;
        constexpr uint16_t BUCKET_SIZE = 4U * sampling::ADC_UNITS_PER_COUNT;
        constexpr uint16_t BUCKET_DEFICIT = FULL_SCALE - UINT8_MAX * BUCKET_SIZE;
        if (amplitude >= FULL_SCALE)
            return UINT8_MAX;

        // The exact scaled value is quotient plus a fractional correction:
        // (255 * remainder - BUCKET_DEFICIT * quotient) / FULL_SCALE.
        // Its magnitude is less than one, so truncation only needs a comparison.
        const uint16_t quotient = amplitude / BUCKET_SIZE;
        const uint16_t remainder = amplitude % BUCKET_SIZE;
        return static_cast<uint8_t>(quotient - (UINT8_MAX * remainder < BUCKET_DEFICIT * quotient));
    }
}

namespace makerslln
{
    namespace picosound
    {
        PicoSoundProcessor::PicoSoundProcessor(uint8_t analogPin)
            : _analogPin(analogPin),
              _engine{},
              _lastSlotUs(0),
              _lastLevels{},
              _initialized(false)
        {
        }

        const char* PicoSoundProcessor::begin(
            const float lowCutoffHz, const float highCutoffHz)
        {
            if (!(0.0f < lowCutoffHz && lowCutoffHz < highCutoffHz &&
                  highCutoffHz < sampling::NYQUIST_HZ))
                return "Cutoffs must be positive, ordered, and below the Nyquist frequency.";

            _engine.reset(lowCutoffHz, highCutoffHz);
            _lastSlotUs = arduino::micros();
            _lastLevels = {};
            _initialized = true;
            return nullptr;
        }

        SoundLevels PicoSoundProcessor::sync()
        {
            if (!_initialized)
                return _lastLevels;

            const uint32_t elapsed = arduino::micros() - _lastSlotUs;
            if (elapsed < sampling::SAMPLE_INTERVAL_US)
                return _lastLevels;

            const bool missedSlot = elapsed >= 2 * sampling::SAMPLE_INTERVAL_US;
            const uint32_t lateness = missedSlot
                ? elapsed % sampling::SAMPLE_INTERVAL_US
                : elapsed - sampling::SAMPLE_INTERVAL_US;
            _lastSlotUs += elapsed - lateness;

            const bool tooLate = lateness > sampling::MAX_SAMPLE_LATENESS_US;
            if (missedSlot || tooLate)
                _engine.restart();
            if (tooLate)
                return _lastLevels;

            const uint16_t sample = arduino::analogRead(_analogPin);
            detail::WindowAmplitudes amplitudes{};
            if (!_engine.pushSample(sample, amplitudes))
                return _lastLevels;

            _lastLevels = {
                scaleAmplitude(amplitudes.raw),
                scaleAmplitude(amplitudes.low),
                scaleAmplitude(amplitudes.mid),
                scaleAmplitude(amplitudes.high),
                false
            };
            auto result = _lastLevels;
            result.updated = true;
            return result;
        }
    }
}
