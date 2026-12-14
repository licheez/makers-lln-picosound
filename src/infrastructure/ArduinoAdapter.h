/**
 * @file ArduinoAdapter.h
 * @brief Declares the Arduino operations used for microphone sampling.
 */

#ifndef MAKERSLLN_PICOSOUND_ARDUINOADAPTER_H
#define MAKERSLLN_PICOSOUND_ARDUINOADAPTER_H

#include <stdint.h>

namespace makerslln
{
    namespace infrastructure
    {
        namespace arduino
        {
            /**
             * @brief Reads the Arduino uptime counter.
             * @return Elapsed microseconds, wrapping at the 32-bit boundary.
             */
            uint32_t micros();

            /**
             * @brief Performs one synchronous analog read.
             * @param pin Arduino analog input connected to the microphone.
             * @return Raw ADC sample from 0 to 1023, stored as a uint16_t.
             * @pre The Arduino core provides 10-bit analog readings.
             * @details V1 uses the core's ADC settings and performs no
             * resolution conversion.
             */
            uint16_t analogRead(uint8_t pin);
        } // arduino
    } // infrastructure
} // makerslln

#endif // MAKERSLLN_PICOSOUND_ARDUINOADAPTER_H
