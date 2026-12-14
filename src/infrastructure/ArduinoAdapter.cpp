/**
 * @file ArduinoAdapter.cpp
 * @brief Bridges microphone sampling operations to the Arduino core.
 * @see ArduinoAdapter.h
 */

#include "ArduinoAdapter.h"
#include <Arduino.h>

namespace makerslln
{
    namespace infrastructure
    {
        namespace arduino
        {
            uint32_t micros()
            {
                return static_cast<uint32_t>(::micros());
            }

            uint16_t analogRead(const uint8_t pin)
            {
                return static_cast<uint16_t>(::analogRead(pin));
            }
        } // arduino
    } // infrastructure
} // makerslln
